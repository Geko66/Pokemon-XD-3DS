/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
#include "gc_fixture.h"
#include "xd_lzss.h"
#include "xd_test.h"

#include <inttypes.h>
#include <string.h>

enum {
    HEADER = 16,
    WINDOW = 4096,
    ORIGIN = 4078,
    LONG_TOKENS = 550,
    MAX_INPUT = HEADER + 3 * LONG_TOKENS,
    MAX_OUTPUT = 18 * LONG_TOKENS,
    GUARD = 8,
    DIFF_CASES = 60000,
    BAD_CASES = 8192
};

static const XdLzssLimits defaults = XD_LZSS_LIMITS_DEFAULT;
static const uint32_t differential_seed = UINT32_C(0x35d17f2b);
static const uint32_t adversarial_seed = UINT32_C(0x8531a235);

static void header(unsigned char *bytes, uint32_t expanded, uint32_t stored, uint32_t opaque)
{
    memcpy(bytes, "LZSS", 4);
    fixture_be32(bytes + 4, expanded);
    fixture_be32(bytes + 8, stored);
    fixture_be32(bytes + 12, opaque);
}

static void unchanged(const unsigned char *bytes, size_t count, unsigned char sentinel)
{
    for (size_t i = 0; i < count; ++i) {
        CHECK(bytes[i] == sentinel);
    }
}

typedef struct SinkProbe {
    unsigned char bytes[8];
    size_t accepted;
    size_t calls;
    size_t fail_on;
} SinkProbe;

static bool probe_write(void *context, const unsigned char *bytes, size_t count)
{
    SinkProbe *probe = context;
    ++probe->calls;
    if (probe->calls == probe->fail_on) {
        return false;
    }
    CHECK(count > 0 && count <= sizeof probe->bytes - probe->accepted);
    memcpy(probe->bytes + probe->accepted, bytes, count);
    probe->accepted += count;
    return true;
}

static void initial_cells(void)
{
    unsigned char input[19];
    unsigned char output[3];
    header(input, 3, sizeof input, 0);
    input[16] = 0x00;
    unsigned int tail = 0;
    unsigned int distinct_from_spaces = 0;
    for (unsigned int position = 0; position < WINDOW; ++position) {
        input[17] = (unsigned char)position;
        input[18] = (unsigned char)((position / 256u) * 16u);
        XdLzssResult result = xd_lzss_decode(input, sizeof input, output, sizeof output, defaults);
        CHECK(result.code == XD_LZSS_OK && result.tokens == 1 && result.produced == 3);
        unchanged(output, sizeof output, 0);
        if (position >= ORIGIN) {
            ++tail;
        }
        /* In a split initial profile, cells before the initial cursor are
         * spaces. The very first read is before any history can be written.
         */
        if (position < ORIGIN) {
            CHECK(output[0] != 0x20);
            ++distinct_from_spaces;
        }
    }
    CHECK(tail == 18 && distinct_from_spaces == ORIGIN);
    printf("Initial positions=%u, tail=%u, distinct from split space profile=%u\n",
           (unsigned int)WINDOW, tail, distinct_from_spaces);
}

static void contract(void)
{
    unsigned char input[32] = {0};
    unsigned char output[32];
    memset(output, 0x79, sizeof output);
    CHECK(xd_lzss_decode(NULL, 0, NULL, 0, defaults).code == XD_LZSS_TRUNCATED_HEADER);
    CHECK(xd_lzss_decode(NULL, 1, output, sizeof output, defaults).code == XD_LZSS_INVALID_ARGUMENT);
    CHECK(xd_lzss_decode(input, 0, NULL, 1, defaults).code == XD_LZSS_INVALID_ARGUMENT);
    header(input, 0, HEADER, UINT32_C(0x89abcdef));
    XdLzssLimits zero = {HEADER, 0, 0};
    XdLzssResult result = xd_lzss_decode(input, HEADER, NULL, 0, zero);
    CHECK(result.code == XD_LZSS_OK && result.header.reserved == UINT32_C(0x89abcdef));
    CHECK(result.consumed == HEADER && result.produced == 0 && result.tokens == 0);
    fixture_be32(input + 8, HEADER + 1);
    CHECK(xd_lzss_decode(input, HEADER, NULL, 0, zero).code == XD_LZSS_SIZE_MISMATCH);
    result = xd_lzss_decode(input, HEADER + 1, NULL, 0, defaults);
    CHECK(result.code == XD_LZSS_TRAILING_INPUT && result.trailing == 1 && result.consumed == HEADER);
    header(input, UINT32_MAX, HEADER, 0);
    CHECK(xd_lzss_decode(input, HEADER, output, sizeof output, defaults).code == XD_LZSS_LIMIT_EXCEEDED);
    header(input, XD_LZSS_MAX_OUTPUT + 1u, HEADER, 0);
    CHECK(xd_lzss_decode(input, HEADER, output, sizeof output, defaults).code == XD_LZSS_LIMIT_EXCEEDED);
    header(input, XD_LZSS_MAX_OUTPUT, HEADER, 0);
    CHECK(xd_lzss_decode_to(input, HEADER, (XdLzssSink){NULL, NULL, XD_LZSS_MAX_OUTPUT},
                            defaults).code == XD_LZSS_TRUNCATED_CONTROL);
    XdLzssLimits excessive = {UINT32_MAX, XD_LZSS_MAX_OUTPUT + 1u, UINT32_MAX};
    CHECK(xd_lzss_decode(input, HEADER, output, sizeof output, excessive).code == XD_LZSS_INVALID_ARGUMENT);
    header(input, 1, UINT32_MAX, 0);
    CHECK(xd_lzss_decode(input, HEADER, output, sizeof output, defaults).code == XD_LZSS_SIZE_MISMATCH);
    header(input, 1, 0, 0);
    CHECK(xd_lzss_decode(input, HEADER, output, sizeof output, defaults).code == XD_LZSS_SIZE_MISMATCH);
    unchanged(output, sizeof output, 0x79);

    /* Two literals, then an overlapping copy from absolute position 4078. */
    const unsigned char mixed[] = {0xfbu, 'A', 'B', 0xeeu, 0xf3u};
    header(input, 8, HEADER + (uint32_t)sizeof mixed, 0);
    memcpy(input + HEADER, mixed, sizeof mixed);
    CHECK(xd_lzss_decode(input, 21, output, 7, defaults).code == XD_LZSS_OUTPUT_CAPACITY);
    unchanged(output, sizeof output, 0x79);
    result = xd_lzss_decode(input, 21, output + 2, 8, defaults);
    CHECK(result.code == XD_LZSS_OK && result.tokens == 3 && result.consumed == 21);
    CHECK(result.produced == 8 && memcmp(output + 2, "ABABABAB", 8) == 0);
    unchanged(output, 2, 0x79);
    unchanged(output + 10, sizeof output - 10, 0x79);

    SinkProbe probe = {.fail_on = 3};
    XdLzssSink sink = {probe_write, &probe, 8};
    result = xd_lzss_decode_to(input, 21, sink, defaults);
    CHECK(result.code == XD_LZSS_SINK_ERROR && result.produced == 2 && result.consumed == 21);
    CHECK(result.tokens == 2 && probe.calls == 3 && probe.accepted == 2);
    CHECK(memcmp(probe.bytes, "AB", 2) == 0);

    XdLzssLimits quota = {21, 8, 2};
    sink = (XdLzssSink){NULL, NULL, 8};
    result = xd_lzss_decode_to(input, 21, sink, quota);
    CHECK(result.code == XD_LZSS_LIMIT_EXCEEDED && result.produced == 2 && result.consumed == 19);
    quota.max_tokens = 3;
    CHECK(xd_lzss_decode_to(input, 21, sink, quota).code == XD_LZSS_OK);
    quota.max_stored_bytes = 20;
    result = xd_lzss_decode_to(input, 21, sink, quota);
    CHECK(result.code == XD_LZSS_LIMIT_EXCEEDED && result.consumed == 0);
    quota.max_stored_bytes = 21;
    quota.max_output_bytes = 7;
    CHECK(xd_lzss_decode_to(input, 21, sink, quota).code == XD_LZSS_LIMIT_EXCEEDED);

    /* The largest copy from distance one crosses the write cursor wrap. */
    header(input, 19, 20, 0);
    input[16] = 1;
    input[17] = 0xb7;
    input[18] = 0xee;
    input[19] = 0xff;
    result = xd_lzss_decode(input, 20, output, sizeof output, defaults);
    CHECK(result.code == XD_LZSS_OK && result.produced == 19 && result.tokens == 2);
    unchanged(output, 19, 0xb7);
    fixture_be32(input + 4, 18);
    memset(output, 0x79, sizeof output);
    result = xd_lzss_decode(input, 20, output, sizeof output, defaults);
    CHECK(result.code == XD_LZSS_EXCESS_OUTPUT && result.produced == 1 && result.consumed == 20);
    CHECK(output[0] == 0xb7);
    unchanged(output + 1, sizeof output - 1, 0x79);
    initial_cells();
    puts("Literal, overlap, wrap, bounds, accounting and callback contract PASS");
}

static uint32_t random_value(uint32_t *state)
{
    *state ^= *state << 13;
    *state ^= *state >> 17;
    *state ^= *state << 5;
    return *state;
}

typedef struct Coverage {
    unsigned int literals;
    unsigned int references;
    unsigned int first_group_empty;
    unsigned int input_groups_full;
    unsigned int input_last_group_partial;
    unsigned int min_reference;
    unsigned int max_reference;
    unsigned int min_distance;
    unsigned int max_distance;
    unsigned int prehistory;
    unsigned int overlap;
    unsigned int read_wrap;
    unsigned int write_wrap;
    unsigned int multiple_rings;
} Coverage;

static void differential(void)
{
    uint32_t seed = differential_seed;
    Coverage coverage = {0};
    unsigned char wire[MAX_INPUT];
    unsigned char timeline[WINDOW + MAX_OUTPUT];
    unsigned char decoded[MAX_OUTPUT + 2 * GUARD];
    memset(timeline, 0, WINDOW);
    for (unsigned int trial = 0; trial < DIFF_CASES; ++trial) {
        unsigned int tokens = random_value(&seed) % 65u;
        if (trial % 300u == 0) {
            tokens = LONG_TOKENS;
        }
        bool literals_only = trial % 11u == 1;
        bool references_only = trial % 11u == 2 || tokens == LONG_TOKENS;
        uint32_t stored = HEADER;
        unsigned int end = WINDOW;
        unsigned int control = 0;
        for (unsigned int token = 0; token < tokens; ++token) {
            if (token % 8u == 0) {
                control = stored++;
                wire[control] = 0;
            }
            if (literals_only || (!references_only && random_value(&seed) % 2u == 0)) {
                unsigned char value = (unsigned char)random_value(&seed);
                wire[control] |= (unsigned char)(1u << (token % 8u));
                wire[stored++] = value;
                timeline[end++] = value;
                ++coverage.literals;
            } else {
                unsigned int length = 3u + random_value(&seed) % 16u;
                unsigned int distance = 1u + random_value(&seed) % WINDOW;
                if (tokens == LONG_TOKENS) {
                    length = 18;
                }
                if (token % 7u == 0) {
                    distance = 1;
                } else if (token % 7u == 1) {
                    distance = WINDOW;
                }
                /* The oracle copies from linear time. Only serialization maps
                 * the chosen distance onto an absolute ring address.
                 */
                unsigned int position = (ORIGIN + end - distance) % WINDOW;
                wire[stored++] = (unsigned char)(position % 256u);
                wire[stored++] = (unsigned char)(16u * (position / 256u) + length - 3u);
                ++coverage.references;
                coverage.min_reference += length == 3;
                coverage.max_reference += length == 18;
                coverage.min_distance += distance == 1;
                coverage.max_distance += distance == WINDOW;
                coverage.prehistory += end - distance < WINDOW;
                coverage.overlap += distance < length;
                coverage.read_wrap += position + length > WINDOW;
                coverage.write_wrap += (ORIGIN + end) % WINDOW + length > WINDOW;
                for (unsigned int i = 0; i < length; ++i) {
                    timeline[end] = timeline[end - distance];
                    ++end;
                }
            }
        }
        coverage.first_group_empty += tokens == 0;
        coverage.input_groups_full += tokens >= 8;
        coverage.input_last_group_partial += tokens % 8u != 0;
        unsigned int expanded = end - WINDOW;
        coverage.multiple_rings += expanded > 2u * WINDOW;
        uint32_t opaque = random_value(&seed);
        header(wire, expanded, stored, opaque);
        memset(decoded, 0xe7, expanded + 2u * GUARD);
        XdLzssResult result = xd_lzss_decode(wire, stored, decoded + GUARD, expanded, defaults);
        if (result.code != XD_LZSS_OK || result.consumed != stored || result.produced != expanded ||
            result.tokens != tokens || result.trailing != 0 || result.header.reserved != opaque ||
            memcmp(decoded + GUARD, timeline + WINDOW, expanded) != 0) {
            fprintf(stderr, "Differential seed=%08" PRIx32 " trial=%u code=%d\n",
                    differential_seed, trial, (int)result.code);
            exit(EXIT_FAILURE);
        }
        unchanged(decoded, GUARD, 0xe7);
        unchanged(decoded + GUARD + expanded, GUARD, 0xe7);
    }
    CHECK(coverage.literals && coverage.references && coverage.first_group_empty &&
          coverage.input_groups_full && coverage.input_last_group_partial &&
          coverage.min_reference && coverage.max_reference && coverage.min_distance &&
          coverage.max_distance && coverage.prehistory && coverage.overlap && coverage.read_wrap &&
          coverage.write_wrap && coverage.multiple_rings);
    printf("Differential cases=%u seed=%08" PRIx32 " failures=0\n",
           (unsigned int)DIFF_CASES, differential_seed);
    printf("literals=%u refs=%u empty=%u full_group_cases=%u partial_last_group=%u "
           "min_len=%u max_len=%u dist1=%u dist4096=%u prehistory=%u overlap=%u "
           "read_wrap=%u write_wrap=%u multiple_rings=%u\n",
           coverage.literals, coverage.references, coverage.first_group_empty,
           coverage.input_groups_full, coverage.input_last_group_partial, coverage.min_reference,
           coverage.max_reference, coverage.min_distance, coverage.max_distance, coverage.prehistory,
           coverage.overlap, coverage.read_wrap, coverage.write_wrap, coverage.multiple_rings);
}

static void adversarial(void)
{
    static const unsigned char payload[] = {0xff, 1, 2, 3, 4, 5, 6, 7, 8, 0, 0xf5, 0xf0};
    unsigned char input[HEADER + sizeof payload + 1];
    unsigned char output[32];
    for (uint32_t length = 0; length < HEADER + sizeof payload; ++length) {
        header(input, 11, length, 0);
        memcpy(input + HEADER, payload, sizeof payload);
        XdLzssCode expected = XD_LZSS_TRUNCATED_HEADER;
        uint32_t consumed = 0;
        uint32_t produced = 0;
        if (length == HEADER || length == HEADER + 9) {
            expected = XD_LZSS_TRUNCATED_CONTROL;
            consumed = length;
            produced = length - HEADER == 0 ? 0u : 8u;
        } else if (length > HEADER && length < HEADER + 9) {
            expected = XD_LZSS_TRUNCATED_LITERAL;
            consumed = length;
            produced = length - HEADER - 1;
        } else if (length > HEADER + 9) {
            expected = XD_LZSS_TRUNCATED_REFERENCE;
            consumed = HEADER + 10;
            produced = 8;
        }
        memset(output, 0x3c, sizeof output);
        XdLzssResult result = xd_lzss_decode(input, length, output + 1, 11, defaults);
        CHECK(result.code == expected && result.consumed == consumed && result.produced == produced);
        CHECK(result.tokens == produced && output[0] == 0x3c);
        unchanged(output + 1 + produced, sizeof output - 1 - produced, 0x3c);
    }
    uint32_t seed = adversarial_seed;
    unsigned int buckets[8] = {0};
    for (unsigned int trial = 0; trial < BAD_CASES; ++trial) {
        uint32_t stored = HEADER + (uint32_t)sizeof payload;
        header(input, 11, stored, random_value(&seed));
        memcpy(input + HEADER, payload, sizeof payload);
        XdLzssLimits limits = defaults;
        size_t capacity = 11;
        unsigned int kind = trial % 8u;
        ++buckets[kind];
        XdLzssCode expected = XD_LZSS_OK;
        switch (kind) {
        case 0:
            input[random_value(&seed) % 4u] ^= 0x80u;
            expected = XD_LZSS_BAD_MAGIC;
            break;
        case 1:
            fixture_be32(input + 8, stored ^ (1u << (random_value(&seed) % 32u)));
            expected = XD_LZSS_SIZE_MISMATCH;
            break;
        case 2:
            input[stored++] = (unsigned char)random_value(&seed);
            fixture_be32(input + 8, stored);
            expected = XD_LZSS_TRAILING_INPUT;
            break;
        case 3:
            fixture_be32(input + 4, 9u + random_value(&seed) % 2u);
            expected = XD_LZSS_EXCESS_OUTPUT;
            break;
        case 4:
            capacity = random_value(&seed) % 11u;
            expected = XD_LZSS_OUTPUT_CAPACITY;
            break;
        case 5:
            limits.max_tokens = random_value(&seed) % 9u;
            expected = XD_LZSS_LIMIT_EXCEEDED;
            break;
        case 6:
            --stored;
            fixture_be32(input + 8, stored);
            expected = XD_LZSS_TRUNCATED_REFERENCE;
            break;
        case 7: {
            size_t byte = HEADER + random_value(&seed) % sizeof payload;
            input[byte] ^= (unsigned char)random_value(&seed);
            break;
        }
        }
        memset(output, 0x3c, sizeof output);
        XdLzssResult result = xd_lzss_decode(input, stored, output + 1, capacity, limits);
        CHECK(result.produced <= capacity && result.consumed <= stored && output[0] == 0x3c);
        unchanged(output + 1 + result.produced, sizeof output - 1 - result.produced, 0x3c);
        if (kind != 7) {
            CHECK(result.code == expected);
        }
        if (result.code == XD_LZSS_OK) {
            CHECK(result.produced == result.header.expanded_size && result.consumed == stored);
        }
    }
    printf("Adversarial cases=%u seed=%08" PRIx32 " failures=0, prefix cuts=%zu\n",
           (unsigned int)BAD_CASES, adversarial_seed, HEADER + sizeof payload);
    printf("bad_magic=%u bad_size=%u trailing=%u excess_output=%u small_sink=%u "
           "token_quota=%u truncated_ref=%u payload_mutation=%u\n",
           buckets[0], buckets[1], buckets[2], buckets[3], buckets[4],
           buckets[5], buckets[6], buckets[7]);
}

int main(int argc, char **argv)
{
    CHECK(argc == 2);
    if (strcmp(argv[1], "contract") == 0) {
        contract();
    } else if (strcmp(argv[1], "differential") == 0) {
        differential();
    } else {
        CHECK(strcmp(argv[1], "adversarial") == 0);
        adversarial();
    }
    return EXIT_SUCCESS;
}
