/* fwscan_posix.c - firmware pipeline for macOS (and Linux).
 * Locates UEFIExtract next to the executable (or in PATH), runs it on the
 * image, then walks <image>.dump for *AMITSESetup/body.bin nodes. */
#if !defined(__APPLE__) && !defined(_DEFAULT_SOURCE)
#define _DEFAULT_SOURCE   /* expose readlink() with -std=c11 on Linux */
#endif
#include "fwscan.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <stdint.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <dirent.h>
#include <limits.h>

#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

static void emitf(amitse_line_cb cb, void *user, const char *fmt, ...) {
    char buf[600];
    va_list ap; va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    cb(buf, user);
}

/* Directory holding the running executable, or empty string on failure. */
static void exe_dir(char *out, size_t cap) {
    char path[PATH_MAX];
    path[0] = '\0';
#ifdef __APPLE__
    uint32_t sz = sizeof path;
    if (_NSGetExecutablePath(path, &sz) != 0) { out[0] = '\0'; return; }
#else
    ssize_t n = readlink("/proc/self/exe", path, sizeof path - 1);
    if (n <= 0) { out[0] = '\0'; return; }
    path[n] = '\0';
#endif
    char *slash = strrchr(path, '/');
    if (slash) *slash = '\0';
    snprintf(out, cap, "%s", path);
}

/* Run UEFIExtract on imagePath, discarding its output. *found_tool is set to
 * 0 if the tool could not be launched at all. (A non-zero exit is common and
 * harmless, so its status is otherwise ignored.) */
static void run_uefiextract(const char *imagePath, amitse_line_cb cb, void *user,
                            int *found_tool) {
    char dir[PATH_MAX], tool[PATH_MAX];
    exe_dir(dir, sizeof dir);
    int have_local = 0;
    if (dir[0]) {
        snprintf(tool, sizeof tool, "%s/UEFIExtract", dir);
        if (access(tool, X_OK) == 0) have_local = 1;
    }
    const char *argv0 = have_local ? tool : "UEFIExtract";

    pid_t pid = fork();
    if (pid < 0) { *found_tool = 0; return; }
    if (pid == 0) {
        int dn = open("/dev/null", O_WRONLY);
        if (dn >= 0) { dup2(dn, 1); dup2(dn, 2); if (dn > 2) close(dn); }
        char *argv[] = { (char *)argv0, (char *)imagePath, NULL };
        if (have_local) execv(argv0, argv);
        else            execvp(argv0, argv);   /* search PATH */
        _exit(127);                             /* exec failed */
    }
    int status = 0;
    while (waitpid(pid, &status, 0) < 0) { /* retry on EINTR */ }
    if (WIFEXITED(status) && WEXITSTATUS(status) == 127) {
        *found_tool = 0;
        emitf(cb, user, "ERROR: UEFIExtract could not be launched.");
        emitf(cb, user, "Place the UEFIExtract binary next to this app "
                        "(or in your PATH) and try again.");
        return;
    }
    *found_tool = 1;
}

static int is_dir(const char *p) {
    struct stat st;
    return stat(p, &st) == 0 && S_ISDIR(st.st_mode);
}

static void walk(const char *dirpath, int depth, amitse_collector *col) {
    if (depth > 64) return;                 /* guard against odd trees */
    DIR *d = opendir(dirpath);
    if (!d) return;
    /* Path buffers on the HEAP, not the stack: walk() recurses once per level,
     * and large per-frame stack buffers overflow small thread stacks (e.g. the
     * 512 KB stack of a macOS background dispatch queue) on deep dump trees. */
    char *child = (char *)malloc(PATH_MAX);
    char *body  = (char *)malloc(PATH_MAX);
    if (child && body) {
        struct dirent *e;
        while ((e = readdir(d)) != NULL) {
            if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0) continue;
            snprintf(child, PATH_MAX, "%s/%s", dirpath, e->d_name);

            if (amitse_ends_with(e->d_name, "AMITSESetup")) {
                snprintf(body, PATH_MAX, "%s/body.bin", child);
                amitse_scan_body_file(body, col);
            }
            if (is_dir(child)) walk(child, depth + 1, col);
        }
    }
    free(child); free(body);
    closedir(d);
}

int amitse_process_image(const char *imagePath, amitse_line_cb cb, void *user) {
    int found_tool = 0;
    run_uefiextract(imagePath, cb, user, &found_tool);
    if (!found_tool) return -1;

    char dump[PATH_MAX];
    snprintf(dump, sizeof dump, "%s.dump", imagePath);
    if (!is_dir(dump)) {
        emitf(cb, user, "ERROR: UEFIExtract did not produce a dump directory.");
        return -1;
    }

    amitse_collector *col = amitse_collector_new();
    walk(dump, 0, col);

    size_t n = amitse_collector_count(col);
    for (size_t i = 0; i < n; ++i)
        emitf(cb, user, "Possible password match found: %s",
              amitse_collector_get(col, i));
    if (n == 0)
        emitf(cb, user, "No possible password match found.");

    amitse_collector_free(col);
    return (int)n;
}
