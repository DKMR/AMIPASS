/* fwscan.h - firmware-image pipeline shared by both GUI front-ends.
 *
 * Mirrors the original script: run UEFIExtract on a firmware image to produce
 * <image>.dump, recursively find *AMITSESetup nodes, read each body.bin and
 * decode every 40-byte record. Decoded passwords are collected and
 * de-duplicated, then reported as one clean line each.
 */
#ifndef AMIPASS_FWSCAN_H
#define AMIPASS_FWSCAN_H

#include <stddef.h>

/* Receives one output line at a time (no trailing newline). */
typedef void (*amitse_line_cb)(const char *line, void *user);

/* Full pipeline on a firmware image. Returns the number of unique password
 * matches found (>=0), or -1 on a hard failure (UEFIExtract not found,
 * extraction failed, or no dump produced). Result/error lines are emitted
 * through cb so a UI can show them verbatim. Implemented per platform in
 * fwscan_posix.c / fwscan_win.c. */
int amitse_process_image(const char *imagePath, amitse_line_cb cb, void *user);

/* --- shared helpers (fwscan_common.c) --- */

/* 1 if `s` ends with `suffix`. */
int amitse_ends_with(const char *s, const char *suffix);

/* Collector of unique, non-empty decoded passwords across one run. */
typedef struct amitse_collector amitse_collector;
amitse_collector *amitse_collector_new(void);
void              amitse_collector_free(amitse_collector *c);
size_t            amitse_collector_count(const amitse_collector *c);
const char       *amitse_collector_get(const amitse_collector *c, size_t i);

/* Read bodyPath, scan it for password records, and add each unique non-empty
 * decode to the collector. */
void amitse_scan_body_file(const char *bodyPath, amitse_collector *c);

#endif /* AMIPASS_FWSCAN_H */
