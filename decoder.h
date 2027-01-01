/* decoder.h - portable pure-C core for AMITSESetup password recovery.
 *
 * This is a faithful port of the decode/scan logic from the original
 * AMITSEDecrypt.py. It depends on nothing outside the C standard library
 * and is shared unchanged by the Windows and macOS front-ends.
 */
#ifndef AMITSE_DECODER_H
#define AMITSE_DECODER_H

#include <stddef.h>
#include <stdint.h>

/* Each password hash record in an AMITSESetup body.bin is 40 bytes. */
#define AMITSE_HASH_LEN 40

/* Decode one 40-byte hash into a NUL-terminated password string.
 *
 * `out` must be at least AMITSE_DECODE_OUT_MIN bytes. On return it holds the
 * decoded password as UTF-8 (invalid byte sequences dropped, matching the
 * Python decode(errors="ignore")). Returns the string length in bytes.
 */
#define AMITSE_DECODE_OUT_MIN 64
size_t amitse_decode(const uint8_t hash[AMITSE_HASH_LEN], char *out);

/* Callback invoked once per non-zero hash record found while scanning a
 * body.bin buffer. `offset` is the byte offset of the record within the
 * buffer; `password` is the decoded, NUL-terminated string (valid only for
 * the duration of the call). `user` is passed through untouched.
 */
typedef void (*amitse_result_cb)(size_t offset, const char *password, void *user);

/* Scan a body.bin buffer in 40-byte records (exactly like the Python loop),
 * skipping all-zero records, and invoke `cb` for each decoded candidate.
 * Returns the number of candidates reported.
 */
size_t amitse_scan_buffer(const uint8_t *data, size_t len,
                          amitse_result_cb cb, void *user);

#endif /* AMITSE_DECODER_H */
