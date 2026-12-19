/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
#ifndef XD_EXTRACTOR_LZSS_INTERNAL_H
#define XD_EXTRACTOR_LZSS_INTERNAL_H

#include "xd_lzss.h"

typedef bool (*XdLzssRead)(void *context, uint32_t offset, unsigned char *bytes, size_t count);

/* The reader receives only requests wholly contained in the input extent. */
XdLzssResult xd_lzss_decode_reader(XdLzssRead read, void *context, uint64_t length,
                                  XdLzssSink sink, XdLzssLimits limits,
                                  const XdLzssHeader *expected);

#endif
