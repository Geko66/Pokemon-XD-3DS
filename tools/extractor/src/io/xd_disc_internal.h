/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
#ifndef XD_EXTRACTOR_DISC_INTERNAL_H
#define XD_EXTRACTOR_DISC_INTERNAL_H

#include "xd_disc.h"

enum {
    XD_CISO_HEADER_SIZE = 0x8000,
    XD_CISO_MAP_ENTRIES = 0x7ff8,
    XD_CISO_MAX_BLOCK = 0x200000,
    XD_NKIT_V2_MAP_BYTES = 508
};

typedef struct XdCisoMap {
    uint16_t prefix[XD_CISO_MAP_ENTRIES + 1];
    unsigned char padding[XD_NKIT_V2_MAP_BYTES];
} XdCisoMap;

struct XdDiscState {
    XdFileSource source;
    XdDiscInfo info;
    XdCisoMap *map;
};

static inline XdDiscResult xd_disc_result(XdDiscCode code)
{
    return (XdDiscResult){.code = code};
}

static inline XdDiscResult xd_disc_from_source(XdSourceResult result)
{
    return (XdDiscResult){.code = result == XD_SOURCE_OK ? XD_DISC_OK : XD_DISC_SOURCE_ERROR,
                          .source_error = result};
}

XdDiscResult xd_ciso_open(struct XdDiscState *state, uint64_t logical_size);
XdDiscResult xd_nkit_inspect(struct XdDiscState *state);
bool xd_nkit_padding_hint(const XdCisoMap *map, size_t index);
XdDiscCoverage xd_ciso_coverage(const struct XdDiscState *state, uint64_t offset);
XdDiscResult xd_ciso_read(struct XdDiscState *state, uint64_t offset, size_t length, void *dest);

#endif
