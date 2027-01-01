/* decoder.c - portable pure-C core. Faithful port of AMITSEDecrypt.py. */
#include "decoder.h"
#include <string.h>

/* The 320-bit (40-byte) XOR key from the original script, big-endian:
 * 0x5B93B62611BA6C4DC7E022747D07D89A332E8EC1E95444E89F7BFA0E55A2B0350BC9665CC1EF1C83
 * Byte 0 is the most-significant byte, matching Python's big-endian int. */
static const uint8_t KEY[AMITSE_HASH_LEN] = {
    0x5B, 0x93, 0xB6, 0x26, 0x11, 0xBA, 0x6C, 0x4D,
    0xC7, 0xE0, 0x22, 0x74, 0x7D, 0x07, 0xD8, 0x9A,
    0x33, 0x2E, 0x8E, 0xC1, 0xE9, 0x54, 0x44, 0xE8,
    0x9F, 0x7B, 0xFA, 0x0E, 0x55, 0xA2, 0xB0, 0x35,
    0x0B, 0xC9, 0x66, 0x5C, 0xC1, 0xEF, 0x1C, 0x83
};

static char hex_nibble(unsigned v) { return "0123456789abcdef"[v & 0xF]; }

static int hex_val(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

/* Copy src[0..n) into dst, keeping only well-formed UTF-8 and dropping
 * invalid bytes via the Unicode "maximal subpart" rule. This matches
 * CPython's bytes.decode("utf-8", errors="ignore"). Returns bytes written.
 * For pure-ASCII input (the normal case) this is a straight copy. */
static size_t utf8_ignore(const uint8_t *src, size_t n, char *dst) {
    size_t i = 0, o = 0;
    while (i < n) {
        uint8_t b = src[i];
        if (b < 0x80) {                 /* ASCII */
            dst[o++] = (char)b;
            i += 1;
            continue;
        }
        /* Determine expected length and continuation-byte ranges. */
        int need = 0;            /* total bytes in sequence */
        uint8_t lo2 = 0x80, hi2 = 0xBF; /* valid range for 2nd byte */
        if (b >= 0xC2 && b <= 0xDF)      { need = 2; }
        else if (b == 0xE0)              { need = 3; lo2 = 0xA0; }
        else if (b >= 0xE1 && b <= 0xEC) { need = 3; }
        else if (b == 0xED)              { need = 3; hi2 = 0x9F; }
        else if (b >= 0xEE && b <= 0xEF) { need = 3; }
        else if (b == 0xF0)              { need = 4; lo2 = 0x90; }
        else if (b >= 0xF1 && b <= 0xF3) { need = 4; }
        else if (b == 0xF4)              { need = 4; hi2 = 0x8F; }
        else { i += 1; continue; }       /* invalid start byte: drop 1 */

        /* Validate continuation bytes; drop maximal valid subpart on failure. */
        size_t matched = 1;
        int ok = 1;
        for (int k = 1; k < need; ++k) {
            if (i + (size_t)k >= n) { ok = 0; break; }
            uint8_t c = src[i + k];
            uint8_t lo = (k == 1) ? lo2 : 0x80;
            uint8_t hi = (k == 1) ? hi2 : 0xBF;
            if (c < lo || c > hi) { ok = 0; break; }
            matched++;
        }
        if (ok) {
            for (int k = 0; k < need; ++k) dst[o++] = (char)src[i + k];
            i += (size_t)need;
        } else {
            i += matched;               /* drop the maximal subpart */
        }
    }
    return o;
}

size_t amitse_decode(const uint8_t hash[AMITSE_HASH_LEN], char *out) {
    uint8_t dec[AMITSE_HASH_LEN];
    for (int i = 0; i < AMITSE_HASH_LEN; ++i)
        dec[i] = (uint8_t)(hash[i] ^ KEY[i]);

    /* Build the hex string exactly like Python's hex(int)[2:]:
     * leading zero bytes are dropped, and a leading zero nibble of the
     * first significant byte is dropped too. hex(0) -> "0". */
    char hexbuf[AMITSE_HASH_LEN * 2 + 1];
    size_t hlen = 0;
    int started = 0;
    for (int i = 0; i < AMITSE_HASH_LEN; ++i) {
        unsigned hi = (dec[i] >> 4) & 0xF, lo = dec[i] & 0xF;
        if (started) {
            hexbuf[hlen++] = hex_nibble(hi);
            hexbuf[hlen++] = hex_nibble(lo);
        } else if (hi) {
            hexbuf[hlen++] = hex_nibble(hi);
            hexbuf[hlen++] = hex_nibble(lo);
            started = 1;
        } else if (lo) {
            hexbuf[hlen++] = hex_nibble(lo);
            started = 1;
        }
    }
    if (!started) { hexbuf[hlen++] = '0'; }  /* dec == 0 -> "0" */
    hexbuf[hlen] = '\0';

    /* Keep nibbles at positions where (i % 4) < 2, matching the Python loop. */
    char fin[AMITSE_HASH_LEN * 2 + 1];
    size_t flen = 0;
    for (size_t i = 0; i < hlen; ++i)
        if ((i % 4) < 2) fin[flen++] = hexbuf[i];

    /* Python would raise on an odd-length hex string (bytes.fromhex). Real
     * records are always even; we drop a dangling nibble so the GUI can't
     * crash on malformed junk records. */
    if (flen % 2) flen--;

    uint8_t raw[AMITSE_HASH_LEN];
    size_t rlen = 0;
    for (size_t i = 0; i + 1 < flen; i += 2) {
        int a = hex_val(fin[i]), b = hex_val(fin[i + 1]);
        raw[rlen++] = (uint8_t)((a << 4) | b);
    }

    size_t olen = utf8_ignore(raw, rlen, out);
    out[olen] = '\0';
    return olen;
}

size_t amitse_scan_buffer(const uint8_t *data, size_t len,
                          amitse_result_cb cb, void *user) {
    size_t count = 0, t = 0;
    char pw[AMITSE_DECODE_OUT_MIN];
    while ((t + 1) * AMITSE_HASH_LEN <= len) {
        const uint8_t *rec = data + t * AMITSE_HASH_LEN;
        size_t off = t * AMITSE_HASH_LEN;
        t++;

        int nonzero = 0;
        for (int i = 0; i < AMITSE_HASH_LEN; ++i)
            if (rec[i]) { nonzero = 1; break; }
        if (!nonzero) continue;          /* skip all-zero records */

        amitse_decode(rec, pw);
        if (cb) cb(off, pw, user);
        count++;
    }
    return count;
}
