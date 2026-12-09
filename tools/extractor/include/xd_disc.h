/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
#ifndef XD_EXTRACTOR_DISC_H
#define XD_EXTRACTOR_DISC_H

#include "xd_source.h"

#define XD_DISC_WINDOW_MAX XD_SOURCE_WINDOW_MAX
#define XD_DISC_SIZE_UNSPECIFIED UINT64_MAX

typedef enum XdDiscFormat {
    XD_DISC_AUTO,
    XD_DISC_ISO,
    XD_DISC_CISO
} XdDiscFormat;

typedef enum XdDiscCode {
    XD_DISC_OK = 0,
    XD_DISC_INVALID_ARGUMENT,
    XD_DISC_BAD_STATE,
    XD_DISC_UNKNOWN_FORMAT,
    XD_DISC_FORMAT_MISMATCH,
    XD_DISC_MALFORMED,
    XD_DISC_UNSUPPORTED,
    XD_DISC_AMBIGUOUS_LAYOUT,
    XD_DISC_OUT_OF_RANGE,
    XD_DISC_OVERFLOW,
    XD_DISC_LIMIT_EXCEEDED,
    XD_DISC_OUT_OF_MEMORY,
    XD_DISC_SOURCE_ERROR
} XdDiscCode;

typedef struct XdDiscResult {
    XdDiscCode code;
    /* XD_SOURCE_OK unless code is XD_DISC_SOURCE_ERROR. */
    XdSourceResult source_error;
} XdDiscResult;

typedef enum XdDiscSuffix {
    XD_DISC_SUFFIX_NONE,
    XD_DISC_SUFFIX_OPAQUE,
    XD_DISC_SUFFIX_NKIT_V2,
    XD_DISC_SUFFIX_NKIT_TRUNCATED,
    XD_DISC_SUFFIX_NKIT_UNSUPPORTED,
    XD_DISC_SUFFIX_NKIT_INCONSISTENT
} XdDiscSuffix;

typedef struct XdDiscNKitInfo {
    /* The supported header could be decoded, even if its claims disagree. */
    bool fields_available;
    uint16_t header_size;
    uint16_t flags;
    uint64_t declared_size;
    uint32_t declared_crc32;
    unsigned char declared_md5[16];
    unsigned char declared_sha1[20];
    uint64_t declared_xxh64;
    /* Counts are meaningful only with XD_DISC_SUFFIX_NKIT_V2. */
    uint32_t padding_marked_blocks;
    uint32_t unmarked_omitted_blocks;
} XdDiscNKitInfo;

typedef struct XdDiscInfo {
    XdDiscFormat format;
    XdSourceInfo source;
    uint64_t logical_size;
    /* CISO only. All ends are exclusive. */
    uint32_t block_size;
    uint32_t blocks_present;
    uint64_t map_capacity;
    uint64_t stored_logical_end;
    uint64_t mapped_physical_end;
    uint64_t suffix_size;
    XdDiscSuffix suffix;
    XdDiscNKitInfo nkit;
} XdDiscInfo;

typedef enum XdDiscCoverageKind {
    XD_DISC_STORED,
    XD_DISC_VIRTUAL_ZERO
} XdDiscCoverageKind;

typedef struct XdDiscCoverage {
    XdDiscCoverageKind kind;
    /* Length remaining in this block (or ISO view), clipped at logical EOF. */
    uint64_t length;
    bool nkit_padding_hint;
} XdDiscCoverage;

struct XdDiscState;
typedef struct XdDisc {
    struct XdDiscState *state;
} XdDisc;

#define XD_DISC_INIT { NULL }

/* Initialize fresh storage. The view owns one IO-03.1 source, must not be
 * copied, and requires serialized calls per instance. Close before fork.
 * A failed open leaves the view closed. Close is safe repeatedly and on NULL.
 */
void xd_disc_init(XdDisc *disc);
void xd_disc_close(XdDisc *disc);

/* Explicit ISO is flat bytes. AUTO recognizes the CISO signature and offers
 * no fallback to ISO. Explicit ISO rejects a CISO signature. A CISO view
 * needs an independently supplied effective size, including any zero tail.
 * ISO requires XD_DISC_SIZE_UNSPECIFIED. No format here verifies disc identity.
 */
XdDiscResult xd_disc_open(XdDisc *disc, const XdSourcePath *path, XdSourceProfile profile,
                          XdDiscFormat requested, uint64_t ciso_logical_size);

/* Revalidate the underlying source. Only that source can confer stability.
 * A stronger assurance request is forwarded verbatim, including refusal of
 * diagnostics and candidate leases. Outputs stay intact on failure.
 */
XdDiscResult xd_disc_info(const XdDisc *disc, XdDiscInfo *out);
XdDiscResult xd_disc_check(XdDisc *disc, bool require_stable);
XdDiscResult xd_disc_coverage(const XdDisc *disc, uint64_t offset, XdDiscCoverage *out);

/* Validate the whole range and cap it at XD_DISC_WINDOW_MAX. A zero length
 * permits NULL at or before EOF and still checks source state. Positive
 * reads leave dest unchanged on failure. CISO holes read as virtual zero,
 * never as bytes from the physical suffix. No shared cursor is used.
 */
XdDiscResult xd_disc_read_exact(XdDisc *disc, uint64_t offset, uint64_t length,
                                 void *dest, size_t capacity);

#endif
