/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
#ifndef XD_EXTRACTOR_FSYS_H
#define XD_EXTRACTOR_FSYS_H

#include "xd_disc.h"

#define XD_FSYS_HEADER_SIZE 0x60u
#define XD_FSYS_DESCRIPTOR_PREFIX_SIZE 0x30u
#define XD_FSYS_FOOTER_SIZE 0x20u
#define XD_FSYS_MAX_MEMBERS UINT32_C(65536)
#define XD_FSYS_MAX_NAMES_BYTES UINT32_C(8388608)
#define XD_FSYS_MAX_NAME_SCAN UINT32_C(1024)

typedef enum XdFsysCode {
    XD_FSYS_OK = 0,
    XD_FSYS_INVALID_ARGUMENT,
    XD_FSYS_BAD_STATE,
    XD_FSYS_UNRECOGNIZED,
    XD_FSYS_TRUNCATED,
    XD_FSYS_MALFORMED,
    XD_FSYS_UNSUPPORTED_FOOTER,
    XD_FSYS_OUT_OF_RANGE,
    XD_FSYS_OVERFLOW,
    XD_FSYS_LIMIT_EXCEEDED,
    XD_FSYS_OUT_OF_MEMORY,
    XD_FSYS_MISSING_METADATA,
    XD_FSYS_COMPRESSION_INCONSISTENT,
    XD_FSYS_DISC_ERROR
} XdFsysCode;

typedef struct XdFsysResult {
    XdFsysCode code;
    XdDiscResult disc_error;     /* Meaningful only for XD_FSYS_DISC_ERROR. */
} XdFsysResult;

typedef struct XdFsysLimits {
    uint32_t max_members;
    uint32_t max_names_bytes;
    uint32_t max_name_scan;     /* Includes the zero terminator. */
} XdFsysLimits;

#define XD_FSYS_LIMITS_DEFAULT \
    { XD_FSYS_MAX_MEMBERS, XD_FSYS_MAX_NAMES_BYTES, XD_FSYS_MAX_NAME_SCAN }

typedef struct XdFsysInfo {
    uint64_t disc_offset;
    uint32_t declared_size;
    uint32_t member_count;
    uint32_t table_offset;
    uint32_t names_offset;
    uint32_t names_end;
    uint32_t data_offset;
    uint32_t data_end;
    uint32_t positive_ends_at_footer;
    uint32_t empty_at_footer;
    XdSourceAssurance assurance; /* Assurance sampled at open. */
    unsigned char header[XD_FSYS_HEADER_SIZE];
    unsigned char footer[XD_FSYS_FOOTER_SIZE];
} XdFsysInfo;

typedef struct XdFsysName {
    uint32_t offset;
    const unsigned char *bytes; /* NULL if absent. May contain any nonzero byte. */
    size_t length;             /* Excludes the terminator. */
} XdFsysName;

typedef enum XdFsysCoverage {
    XD_FSYS_EMPTY,
    XD_FSYS_STORED,
    XD_FSYS_VIRTUAL_ZERO,
    XD_FSYS_MIXED
} XdFsysCoverage;

typedef enum XdFsysCompression {
    XD_FSYS_UNCOMPRESSED,
    XD_FSYS_LZSS,
    XD_FSYS_UNKNOWN_COMPRESSION
} XdFsysCompression;

typedef struct XdFsysMember {
    uint32_t index;
    uint32_t descriptor_offset;
    unsigned char descriptor[XD_FSYS_DESCRIPTOR_PREFIX_SIZE];
    uint16_t id;
    uint8_t type;
    uint8_t residual;
    uint32_t flags;
    uint32_t type_index;
    uint32_t data_offset;
    uint64_t disc_offset;
    uint32_t stored_size;
    uint32_t expanded_size;
    XdFsysName name;
    XdFsysName alternate_name;
    XdFsysCoverage coverage;
    XdFsysCompression compression;
    bool range_alias;
    bool prefix_sampled;
    bool has_lzss_magic;
    uint32_t lzss_reserved;    /* Opaque. Available only for XD_FSYS_LZSS. */
} XdFsysMember;

struct XdFsysState;
typedef struct XdFsys {
    struct XdFsysState *state;
} XdFsys;

#define XD_FSYS_INIT { NULL }

/* Initialize fresh storage or use XD_FSYS_INIT. The view owns metadata and
 * borrows the open disc until close. Serialize access to both and do not
 * copy either handle, close/reopen the disc, or fork during that lifetime.
 * Close accepts NULL and repeated calls. It does not close the disc.
 */
void xd_fsys_init(XdFsys *fsys);
void xd_fsys_close(XdFsys *fsys);

/* Open the entire bounded extent, such as a file entry from the FST.
 * NULL limits select defaults. Explicit limits must be positive and at
 * most the defaults. An unsuccessful open of a closed view leaves it
 * closed. Opening an already open view returns XD_FSYS_BAD_STATE.
 */
XdFsysResult xd_fsys_open(XdFsys *fsys, XdDisc *disc, uint64_t offset,
                          uint64_t length, const XdFsysLimits *limits);

/* Queries revalidate the disc and preserve outputs on error. check forwards
 * the requested assurance unchanged. Member indices follow pointer-table
 * order. Name pointers remain readable until close, representing historical
 * bytes after any subsequent source change.
 */
XdFsysResult xd_fsys_check(XdFsys *fsys, bool require_stable);
XdFsysResult xd_fsys_info(XdFsys *fsys, XdFsysInfo *out);
XdFsysResult xd_fsys_member(XdFsys *fsys, uint32_t index, XdFsysMember *out);

#endif
