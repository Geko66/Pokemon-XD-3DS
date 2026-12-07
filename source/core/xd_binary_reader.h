/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
/*
 * xd_binary_reader.h — Bounds-checked reader for in-memory binary data (CORE).
 * Supports unsigned integers in either byte order and copying byte ranges.
 */
#ifndef XD_CORE_BINARY_READER_H
#define XD_CORE_BINARY_READER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Initialize before use and access these fields through the API. A reader
 * initialized to zero is invalid. The reader borrows the input memory. Keep
 * all size bytes readable and unchanged for the lifetime of the reader.
 * Input, reader storage and writable outputs must not overlap. The caller
 * is responsible for pointer validity and the reported sizes.
 */
typedef struct XdBinaryReader {
    const unsigned char *data;
    size_t size;
    size_t position;
    bool initialized;
} XdBinaryReader;

/* Starts at position zero. A NULL buffer is valid only when size is zero.
 * Invalid initialization leaves a supplied reader invalid, even on reuse.
 */
bool xd_binary_reader_init(XdBinaryReader *reader, const void *buffer, size_t size);

/* All calls return false for a NULL reader. After initialization, a failure
 * leaves the position and any output unchanged. Query and integer outputs
 * must be non-NULL. Integer reads consume bytes in the indicated order, with
 * no alignment requirement on the input. The position may equal the size.
 */
bool xd_binary_reader_position(const XdBinaryReader *reader, size_t *out);
bool xd_binary_reader_remaining(const XdBinaryReader *reader, size_t *out);
bool xd_binary_reader_seek(XdBinaryReader *reader, size_t position);
bool xd_binary_reader_skip(XdBinaryReader *reader, size_t count);

bool xd_binary_reader_read_u8(XdBinaryReader *reader, uint8_t *out);
bool xd_binary_reader_read_u16_be(XdBinaryReader *reader, uint16_t *out);
bool xd_binary_reader_read_u32_be(XdBinaryReader *reader, uint32_t *out);
bool xd_binary_reader_read_u64_be(XdBinaryReader *reader, uint64_t *out);
bool xd_binary_reader_read_u16_le(XdBinaryReader *reader, uint16_t *out);
bool xd_binary_reader_read_u32_le(XdBinaryReader *reader, uint32_t *out);
bool xd_binary_reader_read_u64_le(XdBinaryReader *reader, uint64_t *out);

/* Copies count bytes, then advances the position. For a nonzero count,
 * dest must be non-NULL and provide dest_capacity writable bytes, disjoint
 * from the input buffer and reader. A zero count succeeds on a valid reader
 * without using dest or dest_capacity, including at the end of the input.
 */
bool xd_binary_reader_copy(XdBinaryReader *reader, void *dest, size_t dest_capacity, size_t count);

#ifdef __cplusplus
}
#endif

#endif /* XD_CORE_BINARY_READER_H */
