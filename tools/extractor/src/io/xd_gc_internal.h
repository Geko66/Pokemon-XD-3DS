/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
#ifndef XD_EXTRACTOR_GC_INTERNAL_H
#define XD_EXTRACTOR_GC_INTERNAL_H

#include "xd_gamecube.h"

#define XD_GC_BLOCK_SIZE (2u * 1024u * 1024u)
#define XD_GC_BLOCK_COUNT 697u
#define XD_GC_PROTECTED_MAX 23u

typedef struct XdGcLayout {
    XdGcRange protected_ranges[XD_GC_PROTECTED_MAX];
    size_t protected_count;
    bool ciso;
    /* Prefix count of omitted logical slots, obtained through IO-03.2. */
    uint16_t omitted[XD_GC_BLOCK_COUNT + 1u];
} XdGcLayout;

typedef struct XdFst {
    unsigned char *table;
    XdFstEntry *entries;
} XdFst;

bool xd_gc_fits(XdGcRange range, uint64_t limit);
bool xd_gc_intersects(XdGcRange left, XdGcRange right);
XdFstCoverage xd_gc_range_coverage(const XdGcLayout *layout, XdGcRange range);
XdGcResult xd_gc_result(XdGcCode code);
XdGcResult xd_gc_from_disc(XdDiscResult result);

/* A failed load transfers no allocations. Close is safe on a zeroed tree. */
XdGcResult xd_fst_load(XdFst *tree, XdDisc *disc, XdGcInfo *info,
                     const XdGcLayout *layout, const XdFstLimits *limits);
void xd_fst_close(XdFst *tree);

#endif
