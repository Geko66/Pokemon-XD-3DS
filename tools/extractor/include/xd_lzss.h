/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
#ifndef XD_EXTRACTOR_LZSS_H
#define XD_EXTRACTOR_LZSS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define XD_LZSS_HEADER_SIZE 16u
#define XD_LZSS_MAX_OUTPUT UINT32_C(536870912)

typedef enum XdLzssCode {
    XD_LZSS_OK = 0,
    XD_LZSS_INVALID_ARGUMENT,
    XD_LZSS_TRUNCATED_HEADER,
    XD_LZSS_BAD_MAGIC,
    XD_LZSS_SIZE_MISMATCH,
    XD_LZSS_METADATA_MISMATCH,
    XD_LZSS_LIMIT_EXCEEDED,
    XD_LZSS_OUTPUT_CAPACITY,
    XD_LZSS_TRUNCATED_CONTROL,
    XD_LZSS_TRUNCATED_LITERAL,
    XD_LZSS_TRUNCATED_REFERENCE,
    XD_LZSS_EXCESS_OUTPUT,
    XD_LZSS_TRAILING_INPUT,
    XD_LZSS_READ_ERROR,
    XD_LZSS_SINK_ERROR
} XdLzssCode;

typedef struct XdLzssLimits {
    uint32_t max_stored_bytes; /* Entire member, including the header. */
    uint32_t max_output_bytes; /* At most XD_LZSS_MAX_OUTPUT. */
    uint32_t max_tokens;       /* The number of literals and references. */
} XdLzssLimits;

#define XD_LZSS_LIMITS_DEFAULT { UINT32_MAX, XD_LZSS_MAX_OUTPUT, XD_LZSS_MAX_OUTPUT }

typedef struct XdLzssHeader {
    uint32_t expanded_size;
    uint32_t stored_size;
    uint32_t reserved;        /* Opaque, including nonzero values. */
} XdLzssHeader;

typedef struct XdLzssResult {
    XdLzssCode code;
    XdLzssHeader header;       /* Populated once a full LZSS header is recognized. */
    uint32_t consumed;         /* Complete input fields read, including the header. */
    uint32_t produced;         /* Bytes accepted by the sink in complete tokens. */
    uint32_t tokens;           /* Complete tokens accepted by the sink. */
    uint32_t trailing;         /* Unconsumed bytes, for XD_LZSS_TRAILING_INPUT. */
} XdLzssResult;

/* A callback accepts a complete token of 1 to 18 bytes or returns false.
 * The bytes are borrowed for this call only. Callbacks must leave the
 * input and any source handles unchanged, and must not reenter this
 * operation on the same buffers or source handles.
 */
typedef bool (*XdLzssWrite)(void *context, const unsigned char *bytes, size_t count);

typedef struct XdLzssSink {
    XdLzssWrite write;         /* NULL discards output, still enforcing capacity. */
    void *context;             /* Borrowed for the duration of decoding. */
    size_t capacity;           /* Maximum total bytes permitted by the caller. */
} XdLzssSink;

/* Decode exactly one member. The input must remain readable and unchanged
 * throughout the call. NULL input or output is valid only for a zero length
 * or capacity respectively. The input must not overlap any writable output.
 * The caller owns all buffers and the sink context.
 *
 * A zero limit permits zero of the corresponding quantity. Success requires
 * exact output and exact consumption of the supplied extent. On any failure
 * discard all output, including any prefix or side effects of a sink that
 * rejected a token. The buffer overload may leave a written prefix on error.
 */
XdLzssResult xd_lzss_decode_to(const void *input, size_t length, XdLzssSink sink,
                              XdLzssLimits limits);
XdLzssResult xd_lzss_decode(const void *input, size_t length, void *output,
                           size_t capacity, XdLzssLimits limits);

#endif
