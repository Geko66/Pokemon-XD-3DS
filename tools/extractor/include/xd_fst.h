/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
#ifndef XD_EXTRACTOR_FST_H
#define XD_EXTRACTOR_FST_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define XD_FST_MAX_BYTES (32u * 1024u * 1024u)
#define XD_FST_MAX_ENTRIES 262144u
#define XD_FST_MAX_DEPTH 256u
#define XD_FST_MAX_NAME_SCAN 1024u

typedef struct XdFstLimits {
    uint32_t table_bytes;
    uint32_t entries;
    uint32_t directory_depth;  /* Root depth is zero. */
    uint32_t name_scan_bytes;   /* Includes the terminating zero. */
} XdFstLimits;

#define XD_FST_LIMITS_DEFAULT \
    { XD_FST_MAX_BYTES, XD_FST_MAX_ENTRIES, XD_FST_MAX_DEPTH, XD_FST_MAX_NAME_SCAN }

typedef enum XdFstType {
    XD_FST_FILE,
    XD_FST_DIRECTORY
} XdFstType;

typedef enum XdFstCoverage {
    XD_FST_NO_PAYLOAD,
    XD_FST_STORED,
    XD_FST_VIRTUAL_ZERO,
    XD_FST_MIXED
} XdFstCoverage;

typedef struct XdFstEntry {
    uint32_t index;
    uint32_t parent_index;
    XdFstType type;
    uint32_t subtree_end;      /* Exclusive for a directory, zero for a file. */
    uint32_t name_offset;      /* Raw offset into the name table. */
    /* Root has NULL. Every other name is borrowed raw bytes, even if empty. */
    const unsigned char *name;
    size_t name_length;         /* Excludes the terminating zero. */
    uint64_t offset;            /* Meaningful for files only. */
    uint64_t size;
    XdFstCoverage coverage;
    bool duplicate_name;       /* Byte-identical name with the same parent. */
    bool range_alias;           /* Identical positive range on another file. */
    bool range_overlap;         /* Intersection with a different positive range. */
} XdFstEntry;

typedef struct XdFstCounts {
    uint32_t entries;
    uint32_t directories;      /* Includes the root. */
    uint32_t files;
} XdFstCounts;

#endif
