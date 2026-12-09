/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
#include "xd_source_window.h"

_Static_assert(sizeof(size_t) <= sizeof(uint64_t), "unsupported size_t");

XdSourceResult xd_source_read_window(XdFileSource *source, uint64_t offset,
                                     size_t length, void *dest, size_t capacity,
                                     XdBinaryReader *reader)
{
    if (reader == NULL) {
        return XD_SOURCE_INVALID_ARGUMENT;
    }
    XdSourceResult result = xd_source_read_exact(source, offset, (uint64_t)length, dest, capacity);
    if (result == XD_SOURCE_OK) {
        /* The exact read already validated the buffer and length. */
        (void)xd_binary_reader_init(reader, dest, length);
    }
    return result;
}
