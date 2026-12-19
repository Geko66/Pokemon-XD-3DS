/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
#include "xd_lzss_internal.h"
#include "core/xd_binary_reader.h"

#include <string.h>

#define HISTORY_SIZE 4096u
#define HISTORY_MASK (HISTORY_SIZE - 1u)
#define MAX_COPY 18u

typedef struct LzssInput {
    XdLzssRead read;
    void *context;
    uint32_t length;
    uint32_t offset;
} LzssInput;

static XdLzssCode take(LzssInput *input, unsigned char *bytes, uint32_t count,
                       XdLzssCode truncated)
{
    if (count > input->length - input->offset) {
        return truncated;
    }
    if (!input->read(input->context, input->offset, bytes, count)) {
        return XD_LZSS_READ_ERROR;
    }
    input->offset += count;
    return XD_LZSS_OK;
}

static XdLzssCode decode_header(LzssInput *input, XdLzssHeader *header)
{
    unsigned char bytes[XD_LZSS_HEADER_SIZE];
    XdLzssCode code = take(input, bytes, XD_LZSS_HEADER_SIZE, XD_LZSS_TRUNCATED_HEADER);
    if (code != XD_LZSS_OK) {
        return code;
    }
    if (memcmp(bytes, "LZSS", 4u) != 0) {
        return XD_LZSS_BAD_MAGIC;
    }
    XdBinaryReader reader;
    if (!xd_binary_reader_init(&reader, bytes + 4u, sizeof bytes - 4u) ||
        !xd_binary_reader_read_u32_be(&reader, &header->expanded_size) ||
        !xd_binary_reader_read_u32_be(&reader, &header->stored_size) ||
        !xd_binary_reader_read_u32_be(&reader, &header->reserved)) {
        return XD_LZSS_TRUNCATED_HEADER;
    }
    return XD_LZSS_OK;
}

static bool matching_header(const XdLzssHeader *actual, const XdLzssHeader *expected)
{
    return actual->expanded_size == expected->expanded_size &&
           actual->stored_size == expected->stored_size &&
           actual->reserved == expected->reserved;
}

static XdLzssCode decode_tokens(LzssInput *input, XdLzssSink sink,
                               uint32_t max_tokens, XdLzssResult *result)
{
    unsigned char history[HISTORY_SIZE] = {0};
    unsigned int cursor = HISTORY_SIZE - MAX_COPY;
    unsigned char control = 0;
    unsigned int mask = 0;
    while (result->produced < result->header.expanded_size) {
        if (result->tokens == max_tokens) {
            return XD_LZSS_LIMIT_EXCEEDED;
        }
        if (mask == 0) {
            XdLzssCode code = take(input, &control, 1u, XD_LZSS_TRUNCATED_CONTROL);
            if (code != XD_LZSS_OK) {
                return code;
            }
            mask = 1u;
        }
        bool literal = (control & mask) != 0;
        unsigned char token[2];
        XdLzssCode code = literal ? take(input, token, 1u, XD_LZSS_TRUNCATED_LITERAL)
                                  : take(input, token, 2u, XD_LZSS_TRUNCATED_REFERENCE);
        if (code != XD_LZSS_OK) {
            return code;
        }
        unsigned int count = 1;
        unsigned int position = 0;
        if (!literal) {
            /* Every 12-bit position and every encoded length 3..18 is valid. */
            position = (unsigned int)token[0] | (((unsigned int)token[1] & 0xf0u) << 4);
            count = 3u + ((unsigned int)token[1] & 0x0fu);
        }
        if (count > result->header.expanded_size - result->produced) {
            return XD_LZSS_EXCESS_OUTPUT;
        }
        unsigned char output[MAX_COPY];
        for (unsigned int i = 0; i < count; ++i) {
            unsigned char byte = literal ? token[0] : history[position];
            output[i] = byte;
            history[cursor] = byte;
            position = (position + 1u) & HISTORY_MASK;
            cursor = (cursor + 1u) & HISTORY_MASK;
        }
        if (sink.write != NULL && !sink.write(sink.context, output, count)) {
            return XD_LZSS_SINK_ERROR;
        }
        result->produced += count;
        ++result->tokens;
        mask = (mask << 1) & 0xffu;
    }
    result->trailing = input->length - input->offset;
    return result->trailing == 0 ? XD_LZSS_OK : XD_LZSS_TRAILING_INPUT;
}

XdLzssResult xd_lzss_decode_reader(XdLzssRead read, void *context, uint64_t length,
                                  XdLzssSink sink, XdLzssLimits limits,
                                  const XdLzssHeader *expected)
{
    XdLzssResult result = {0};
    if (limits.max_output_bytes > XD_LZSS_MAX_OUTPUT) {
        result.code = XD_LZSS_INVALID_ARGUMENT;
        return result;
    }
    if (length > limits.max_stored_bytes) {
        result.code = XD_LZSS_LIMIT_EXCEEDED;
        return result;
    }
    LzssInput input = {read, context, (uint32_t)length, 0};
    result.code = decode_header(&input, &result.header);
    if (result.code == XD_LZSS_OK) {
        if (input.length != result.header.stored_size) {
            result.code = XD_LZSS_SIZE_MISMATCH;
        } else if (expected != NULL && !matching_header(&result.header, expected)) {
            result.code = XD_LZSS_METADATA_MISMATCH;
        } else if (result.header.expanded_size > limits.max_output_bytes) {
            result.code = XD_LZSS_LIMIT_EXCEEDED;
        } else if (result.header.expanded_size > sink.capacity) {
            result.code = XD_LZSS_OUTPUT_CAPACITY;
        } else {
            result.code = decode_tokens(&input, sink, limits.max_tokens, &result);
        }
    }
    result.consumed = input.offset;
    return result;
}

typedef struct MemoryInput {
    const unsigned char *bytes;
} MemoryInput;

typedef struct MemoryOutput {
    unsigned char *next;
} MemoryOutput;

static bool read_memory(void *context, uint32_t offset, unsigned char *bytes, size_t count)
{
    const MemoryInput *memory = context;
    memcpy(bytes, memory->bytes + offset, count);
    return true;
}

static bool write_memory(void *context, const unsigned char *bytes, size_t count)
{
    MemoryOutput *memory = context;
    memcpy(memory->next, bytes, count);
    memory->next += count;
    return true;
}

XdLzssResult xd_lzss_decode_to(const void *input, size_t length, XdLzssSink sink,
                              XdLzssLimits limits)
{
    if (input == NULL && length != 0) {
        return (XdLzssResult){.code = XD_LZSS_INVALID_ARGUMENT};
    }
    MemoryInput memory = {input};
    return xd_lzss_decode_reader(read_memory, &memory, length, sink, limits, NULL);
}

XdLzssResult xd_lzss_decode(const void *input, size_t length, void *output,
                           size_t capacity, XdLzssLimits limits)
{
    if (output == NULL && capacity != 0) {
        return (XdLzssResult){.code = XD_LZSS_INVALID_ARGUMENT};
    }
    MemoryOutput memory = {output};
    return xd_lzss_decode_to(input, length, (XdLzssSink){write_memory, &memory, capacity},
                             limits);
}
