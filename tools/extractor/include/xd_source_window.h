/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
#ifndef XD_EXTRACTOR_SOURCE_WINDOW_H
#define XD_EXTRACTOR_SOURCE_WINDOW_H

#include "core/xd_binary_reader.h"
#include "xd_source.h"

/* Open an IO-01 view over a successfully staged exact read. The caller owns
 * dest and keeps it readable and unchanged during use of the reader.
 * Reader and destination must be disjoint. Both stay intact on failure.
 */
XdSourceResult xd_source_read_window(XdFileSource *source, uint64_t offset,
                                     size_t length, void *dest, size_t capacity,
                                     XdBinaryReader *reader);

#endif
