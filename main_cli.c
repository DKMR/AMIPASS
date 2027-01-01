/* main_cli.c - portable command-line front-end (Linux/macOS) + test harness.
 *
 * Usage:
 *   amipass_cli <firmware-image>     Full pipeline: run UEFIExtract on the image
 *                                    and print each unique AMI setup password.
 *                                    Needs the UEFIExtract binary next to this
 *                                    tool or on your PATH.
 *   amipass_cli --body <body.bin>    Decode an already-extracted AMITSESetup
 *                                    body.bin directly (no UEFIExtract needed).
 *   amipass_cli --decode-hex         Read 80-hex-char lines (one 40-byte hash
 *                                    each) from stdin; print the decoded bytes
 *                                    as hex. Validates the core vs. the Python.
 */
#include "decoder.h"
#include "fwscan.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int hv(int c){
    if(c>='0'&&c<='9')return c-'0';
    if(c>='a'&&c<='f')return c-'a'+10;
    if(c>='A'&&c<='F')return c-'A'+10;
    return -1;
}

static void line_cb(const char *s, void *user){ (void)user; puts(s); }

static int decode_hex_mode(void){
    char line[256];
    while (fgets(line, sizeof line, stdin)) {
        size_t n=0; uint8_t h[AMITSE_HASH_LEN];
        int hi=-1;
        for (char *p=line; *p; ++p){
            int v=hv((unsigned char)*p);
            if(v<0) continue;
            if(hi<0){ hi=v; } else { if(n<AMITSE_HASH_LEN) h[n++]=(uint8_t)((hi<<4)|v); hi=-1; }
        }
        if (n != AMITSE_HASH_LEN) continue;  /* skip malformed lines */
        char pw[AMITSE_DECODE_OUT_MIN];
        size_t len = amitse_decode(h, pw);
        for (size_t i=0;i<len;i++) printf("%02x", (unsigned char)pw[i]);
        printf("\n");
    }
    return 0;
}

static int body_mode(const char *path){
    amitse_collector *col = amitse_collector_new();
    amitse_scan_body_file(path, col);
    size_t n = amitse_collector_count(col);
    for (size_t i = 0; i < n; ++i)
        printf("Possible password match found: %s\n", amitse_collector_get(col, i));
    if (n == 0)
        printf("No possible password match found.\n");
    amitse_collector_free(col);
    return 0;
}

static void usage(const char *prog){
    fprintf(stderr,
        "AMIPASS - AMI BIOS setup password recovery\n\n"
        "usage:\n"
        "  %s <firmware-image>    run UEFIExtract + scan (needs UEFIExtract on PATH)\n"
        "  %s --body <body.bin>   decode an extracted AMITSESetup body.bin\n"
        "  %s --decode-hex        validation mode (reads 40-byte hashes as hex)\n",
        prog, prog, prog);
}

int main(int argc, char **argv){
    if (argc < 2) { usage(argv[0]); return 2; }

    if (strcmp(argv[1], "--decode-hex") == 0)
        return decode_hex_mode();

    if (strcmp(argv[1], "--body") == 0) {
        if (argc < 3) { usage(argv[0]); return 2; }
        return body_mode(argv[2]);
    }

    if (argv[1][0] == '-') { usage(argv[0]); return 2; }

    /* positional argument: a firmware image -> full pipeline */
    int n = amitse_process_image(argv[1], line_cb, NULL);
    return n < 0 ? 1 : 0;
}
