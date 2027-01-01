/* fwscan_win.c - firmware pipeline for Windows.
 * Locates UEFIExtract.exe next to the executable (or in PATH), runs it on the
 * image, then walks <image>.dump for *AMITSESetup\body.bin nodes. */
#include "fwscan.h"
#include <windows.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#define PBUF 32768   /* generous path buffer */

static void emitf(amitse_line_cb cb, void *user, const char *fmt, ...) {
    char buf[700];
    va_list ap; va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    cb(buf, user);
}

static void exe_dir(char *out, size_t cap) {
    char path[PBUF];
    DWORD n = GetModuleFileNameA(NULL, path, (DWORD)sizeof path);
    if (n == 0 || n >= sizeof path) { out[0] = '\0'; return; }
    char *slash = strrchr(path, '\\');
    if (slash) *slash = '\0';
    snprintf(out, cap, "%s", path);
}

/* Run UEFIExtract.exe on imagePath, output discarded. *found_tool is set to 0
 * if the process could not be launched at all. (A non-zero exit is common and
 * harmless, so its status is otherwise ignored.) */
static void run_uefiextract(const char *imagePath, amitse_line_cb cb, void *user,
                            int *found_tool) {
    char dir[PBUF], tool[PBUF];
    exe_dir(dir, sizeof dir);
    int have_local = 0;
    if (dir[0]) {
        snprintf(tool, sizeof tool, "%s\\UEFIExtract.exe", dir);
        DWORD a = GetFileAttributesA(tool);
        if (a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY))
            have_local = 1;
    }
    const char *exe = have_local ? tool : "UEFIExtract.exe";

    char cmd[PBUF];
    snprintf(cmd, sizeof cmd, "\"%s\" \"%s\"", exe, imagePath);

    SECURITY_ATTRIBUTES sa; ZeroMemory(&sa, sizeof sa);
    sa.nLength = sizeof sa; sa.bInheritHandle = TRUE;
    HANDLE nul = CreateFileA("NUL", GENERIC_WRITE, FILE_SHARE_WRITE, &sa,
                             OPEN_EXISTING, 0, NULL);

    STARTUPINFOA si; ZeroMemory(&si, sizeof si); si.cb = sizeof si;
    if (nul != INVALID_HANDLE_VALUE) {
        si.dwFlags = STARTF_USESTDHANDLES;
        si.hStdOutput = nul; si.hStdError = nul;
        si.hStdInput  = GetStdHandle(STD_INPUT_HANDLE);
    }
    PROCESS_INFORMATION pi; ZeroMemory(&pi, sizeof pi);

    BOOL ok = CreateProcessA(NULL, cmd, NULL, NULL, TRUE, CREATE_NO_WINDOW,
                             NULL, NULL, &si, &pi);
    if (!ok) {
        if (nul != INVALID_HANDLE_VALUE) CloseHandle(nul);
        *found_tool = 0;
        emitf(cb, user, "ERROR: UEFIExtract.exe could not be launched.");
        emitf(cb, user, "Place it next to this app (or in your PATH) and try again.");
        return;
    }
    WaitForSingleObject(pi.hProcess, INFINITE);
    CloseHandle(pi.hProcess); CloseHandle(pi.hThread);
    if (nul != INVALID_HANDLE_VALUE) CloseHandle(nul);
    *found_tool = 1;
}

static int is_dir(const char *p) {
    DWORD a = GetFileAttributesA(p);
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
}

static void walk(const char *dirpath, int depth, amitse_collector *col) {
    if (depth > 64) return;
    /* Path buffers live on the HEAP, not the stack. walk() recurses once per
     * directory level; three PBUF (32 KB) buffers per frame would overflow the
     * default 1 MB thread stack after ~10 levels on a real dump tree and crash
     * the process silently (the bug behind "short path crashes"). */
    char *pattern = (char *)malloc(PBUF);
    char *child   = (char *)malloc(PBUF);
    char *body    = (char *)malloc(PBUF);
    if (pattern && child && body) {
        snprintf(pattern, PBUF, "%s\\*", dirpath);
        WIN32_FIND_DATAA fd;
        HANDLE h = FindFirstFileA(pattern, &fd);
        if (h != INVALID_HANDLE_VALUE) {
            do {
                if (strcmp(fd.cFileName, ".") == 0 || strcmp(fd.cFileName, "..") == 0)
                    continue;
                snprintf(child, PBUF, "%s\\%s", dirpath, fd.cFileName);

                if (amitse_ends_with(fd.cFileName, "AMITSESetup")) {
                    snprintf(body, PBUF, "%s\\body.bin", child);
                    amitse_scan_body_file(body, col);
                }
                if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
                    walk(child, depth + 1, col);
            } while (FindNextFileA(h, &fd));
            FindClose(h);
        }
    }
    free(pattern); free(child); free(body);
}

int amitse_process_image(const char *imagePath, amitse_line_cb cb, void *user) {
    int found_tool = 0;
    run_uefiextract(imagePath, cb, user, &found_tool);
    if (!found_tool) return -1;

    char dump[PBUF];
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
