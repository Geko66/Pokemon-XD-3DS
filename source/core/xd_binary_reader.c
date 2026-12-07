/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
#include "core/xd_binary_reader.h"

#include <string.h>

static bool has_bytes(const XdBinaryReader *reader, size_t count)
{
    return reader != NULL && reader->initialized && reader->position <= reader->size &&
           count <= reader->size - reader->position;
}

/* Used only for integer reads, whose widths are always positive. */
static const unsigned char *peek_bytes(const XdBinaryReader *reader, size_t width)
{
    if (!has_bytes(reader, width)) {
        return NULL;
    }
    return reader->data + reader->position;
}

static uint64_t decode_unsigned(const unsigned char *bytes, size_t width, bool little_endian)
{
    uintmax_t value = 0;
    for (size_t index = 0; index < width; ++index) {
        const size_t byte_index = little_endian ? width - 1 - index : index;
        value = (value << 8) | (uintmax_t)bytes[byte_index];
    }
    return (uint64_t)value;
}

bool xd_binary_reader_init(XdBinaryReader *reader, const void *buffer, size_t size)
{
    if (reader == NULL) {
        return false;
    }
    if (buffer == NULL && size != 0) {
        *reader = (XdBinaryReader){0};
        return false;
    }
    *reader = (XdBinaryReader){.data = buffer, .size = size, .initialized = true};
    return true;
}

bool xd_binary_reader_position(const XdBinaryReader *reader, size_t *out)
{
    if (out == NULL || !has_bytes(reader, 0)) {
        return false;
    }
    *out = reader->position;
    return true;
}

bool xd_binary_reader_remaining(const XdBinaryReader *reader, size_t *out)
{
    if (out == NULL || !has_bytes(reader, 0)) {
        return false;
    }
    *out = reader->size - reader->position;
    return true;
}

bool xd_binary_reader_seek(XdBinaryReader *reader, size_t position)
{
    if (!has_bytes(reader, 0) || position > reader->size) {
        return false;
    }
    reader->position = position;
    return true;
}

bool xd_binary_reader_skip(XdBinaryReader *reader, size_t count)
{
    if (!has_bytes(reader, count)) {
        return false;
    }
    reader->position += count;
    return true;
}

bool xd_binary_reader_read_u8(XdBinaryReader *reader, uint8_t *out)
{
    const unsigned char *bytes = out != NULL ? peek_bytes(reader, sizeof(*out)) : NULL;
    if (bytes == NULL) {
        return false;
    }
    *out = (uint8_t)bytes[0];
    reader->position += sizeof(*out);
    return true;
}

bool xd_binary_reader_read_u16_be(XdBinaryReader *reader, uint16_t *out)
{
    const unsigned char *bytes = out != NULL ? peek_bytes(reader, sizeof(*out)) : NULL;
    if (bytes == NULL) {
        return false;
    }
    *out = (uint16_t)decode_unsigned(bytes, sizeof(*out), false);
    reader->position += sizeof(*out);
    return true;
}

bool xd_binary_reader_read_u32_be(XdBinaryReader *reader, uint32_t *out)
{
    const unsigned char *bytes = out != NULL ? peek_bytes(reader, sizeof(*out)) : NULL;
    if (bytes == NULL) {
        return false;
    }
    *out = (uint32_t)decode_unsigned(bytes, sizeof(*out), false);
    reader->position += sizeof(*out);
    return true;
}

bool xd_binary_reader_read_u64_be(XdBinaryReader *reader, uint64_t *out)
{
    const unsigned char *bytes = out != NULL ? peek_bytes(reader, sizeof(*out)) : NULL;
    if (bytes == NULL) {
        return false;
    }
    *out = decode_unsigned(bytes, sizeof(*out), false);
    reader->position += sizeof(*out);
    return true;
}

bool xd_binary_reader_read_u16_le(XdBinaryReader *reader, uint16_t *out)
{
    const unsigned char *bytes = out != NULL ? peek_bytes(reader, sizeof(*out)) : NULL;
    if (bytes == NULL) {
        return false;
    }
    *out = (uint16_t)decode_unsigned(bytes, sizeof(*out), true);
    reader->position += sizeof(*out);
    return true;
}

bool xd_binary_reader_read_u32_le(XdBinaryReader *reader, uint32_t *out)
{
    const unsigned char *bytes = out != NULL ? peek_bytes(reader, sizeof(*out)) : NULL;
    if (bytes == NULL) {
        return false;
    }
    *out = (uint32_t)decode_unsigned(bytes, sizeof(*out), true);
    reader->position += sizeof(*out);
    return true;
}

bool xd_binary_reader_read_u64_le(XdBinaryReader *reader, uint64_t *out)
{
    const unsigned char *bytes = out != NULL ? peek_bytes(reader, sizeof(*out)) : NULL;
    if (bytes == NULL) {
        return false;
    }
    *out = decode_unsigned(bytes, sizeof(*out), true);
    reader->position += sizeof(*out);
    return true;
}

bool xd_binary_reader_copy(XdBinaryReader *reader, void *dest, size_t dest_capacity, size_t count)
{
    if (!has_bytes(reader, count)) {
        return false;
    }
    if (count == 0) {
        return true;
    }
    if (dest == NULL || count > dest_capacity) {
        return false;
    }

    memcpy(dest, reader->data + reader->position, count);
    reader->position += count;
    return true;
}
