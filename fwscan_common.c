/* fwscan_common.c - platform-independent helpers for the firmware pipeline. */
#include "fwscan.h"
#include "decoder.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int amitse_ends_with(const char *s, const char *suffix) {
    size_t ls = strlen(s), lf = strlen(suffix);
    return ls >= lf && memcmp(s + ls - lf, suffix, lf) == 0;
}

/* portable strdup (avoids POSIX/_strdup feature-macro differences) */
static char *dupstr(const char *s) {
    size_t n = strlen(s) + 1;
    char *p = (char *)malloc(n);
    if (p) memcpy(p, s, n);
    return p;
}

struct amitse_collector {
    char **items;
    size_t count, cap;
};

amitse_collector *amitse_collector_new(void) {
    return (amitse_collector *)calloc(1, sizeof(amitse_collector));
}

void amitse_collector_free(amitse_collector *c) {
    if (!c) return;
    for (size_t i = 0; i < c->count; ++i) free(c->items[i]);
    free(c->items);
    free(c);
}

size_t amitse_collector_count(const amitse_collector *c) { return c ? c->count : 0; }

const char *amitse_collector_get(const amitse_collector *c, size_t i) {
    return (c && i < c->count) ? c->items[i] : "";
}

static void collector_add(amitse_collector *c, const char *s) {
    if (!c || !s || s[0] == '\0') return;          /* skip empty decodes */
    for (size_t i = 0; i < c->count; ++i)           /* de-duplicate */
        if (strcmp(c->items[i], s) == 0) return;
    if (c->count == c->cap) {
        size_t nc = c->cap ? c->cap * 2 : 8;
        char **ni = (char **)realloc(c->items, nc * sizeof(*ni));
        if (!ni) return;
        c->items = ni; c->cap = nc;
    }
    char *dup = dupstr(s);
    if (dup) c->items[c->count++] = dup;
}

static void on_record(size_t offset, const char *password, void *user) {
    (void)offset;
    collector_add((amitse_collector *)user, password);
}

void amitse_scan_body_file(const char *bodyPath, amitse_collector *c) {
    FILE *f = fopen(bodyPath, "rb");
    if (!f) return;                 /* a node without body.bin is fine; skip */
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return; }
    long sz = ftell(f);
    if (sz <= 0) { fclose(f); return; }
    if (fseek(f, 0, SEEK_SET) != 0) { fclose(f); return; }

    unsigned char *buf = (unsigned char *)malloc((size_t)sz);
    if (!buf) { fclose(f); return; }
    size_t got = fread(buf, 1, (size_t)sz, f);
    fclose(f);

    amitse_scan_buffer(buf, got, on_record, c);
    free(buf);
}
