/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
#include "xd_disc_internal.h"
#include "core/xd_binary_reader.h"

#include <stdlib.h>
#include <string.h>

_Static_assert(XD_CISO_MAP_ENTRIES <= UINT16_MAX, "CISO rank must fit");
_Static_assert(XD_CISO_MAP_ENTRIES <= SIZE_MAX, "CISO block index must fit");

static XdDiscResult initialize_map(struct XdDiscState *state, const unsigned char *header,
                                   uint64_t logical_size)
{
    XdBinaryReader reader;
    uint32_t block;
    if (!xd_binary_reader_init(&reader, header, XD_CISO_HEADER_SIZE) ||
        !xd_binary_reader_skip(&reader, 4) || !xd_binary_reader_read_u32_le(&reader, &block) ||
        block == 0) {
        return xd_disc_result(XD_DISC_MALFORMED);
    }
    if (block > XD_CISO_MAX_BLOCK) {
        return xd_disc_result(XD_DISC_UNSUPPORTED);
    }

    XdCisoMap *map = calloc(1, sizeof(*map));
    if (map == NULL) {
        return xd_disc_result(XD_DISC_OUT_OF_MEMORY);
    }
    state->map = map;
    uint16_t present_count = 0;
    uint64_t stored_blocks = 0;
    for (size_t i = 0; i < XD_CISO_MAP_ENTRIES; ++i) {
        uint8_t mark;
        if (!xd_binary_reader_read_u8(&reader, &mark) || mark > 1) {
            return xd_disc_result(XD_DISC_MALFORMED);
        }
        if (mark == 1) {
            ++present_count;
            stored_blocks = (uint64_t)i + 1u;
        }
        map->prefix[i + 1] = present_count;
    }

    uint64_t physical_size = state->info.source.size;
    if (present_count > (physical_size - XD_CISO_HEADER_SIZE) / block) {
        return xd_disc_result(XD_DISC_MALFORMED);
    }
    /* Both operands of the capacity product are at most 32 bits. The
     * mapped end is bounded by the subtraction/division check above.
     */
    uint64_t capacity = (uint64_t)XD_CISO_MAP_ENTRIES * block;
    if (logical_size == XD_DISC_SIZE_UNSPECIFIED || logical_size > capacity) {
        return xd_disc_result(XD_DISC_AMBIGUOUS_LAYOUT);
    }
    uint64_t used_blocks = logical_size / block + (logical_size % block != 0 ? 1u : 0u);
    if (stored_blocks > used_blocks) {
        return xd_disc_result(XD_DISC_AMBIGUOUS_LAYOUT);
    }

    state->info.format = XD_DISC_CISO;
    state->info.logical_size = logical_size;
    state->info.block_size = block;
    state->info.blocks_present = present_count;
    state->info.map_capacity = capacity;
    state->info.stored_logical_end = stored_blocks * block;
    state->info.mapped_physical_end = XD_CISO_HEADER_SIZE + (uint64_t)present_count * block;
    state->info.suffix_size = physical_size - state->info.mapped_physical_end;
    return xd_disc_result(XD_DISC_OK);
}

XdDiscResult xd_ciso_open(struct XdDiscState *state, uint64_t logical_size)
{
    if (state->info.source.size < XD_CISO_HEADER_SIZE) {
        return xd_disc_result(XD_DISC_MALFORMED);
    }
    unsigned char header[XD_CISO_HEADER_SIZE];
    XdSourceResult read = xd_source_read_exact(&state->source, 0, sizeof(header),
                                               header, sizeof(header));
    if (read != XD_SOURCE_OK) {
        return xd_disc_from_source(read);
    }
    /* The signature probe and the full header are separate reads. */
    if (memcmp(header, "CISO", 4) != 0) {
        return xd_disc_result(XD_DISC_MALFORMED);
    }
    XdDiscResult result = initialize_map(state, header, logical_size);
    return result.code == XD_DISC_OK ? xd_nkit_inspect(state) : result;
}

XdDiscCoverage xd_ciso_coverage(const struct XdDiscState *state, uint64_t offset)
{
    uint64_t block = state->info.block_size;
    size_t index = (size_t)(offset / block);
    uint64_t span = block - offset % block;
    uint64_t left = state->info.logical_size - offset;
    bool hole = state->map->prefix[index] == state->map->prefix[index + 1];
    return (XdDiscCoverage){
        .kind = hole ? XD_DISC_VIRTUAL_ZERO : XD_DISC_STORED,
        .length = span < left ? span : left,
        .nkit_padding_hint = hole && state->info.suffix == XD_DISC_SUFFIX_NKIT_V2 &&
                             xd_nkit_padding_hint(state->map, index)
    };
}

static XdDiscResult read_present(struct XdDiscState *state, uint64_t offset,
                                 unsigned char *dest, size_t length)
{
    uint64_t block = state->info.block_size;
    size_t index = (size_t)(offset / block);
    uint64_t physical = XD_CISO_HEADER_SIZE + (uint64_t)state->map->prefix[index] * block;
    physical += offset % block;
    uint64_t mapped_end = state->info.mapped_physical_end;
    if (physical > mapped_end || (uint64_t)length > mapped_end - physical) {
        return xd_disc_result(XD_DISC_MALFORMED);
    }
    for (size_t done = 0; done < length;) {
        size_t count = 0;
        XdSourceResult read = xd_source_read_some(&state->source, physical + (uint64_t)done,
                                                  (uint64_t)(length - done), dest + done,
                                                  length - done, &count);
        if (read != XD_SOURCE_OK) {
            return xd_disc_from_source(read);
        }
        done += count;
    }
    return xd_disc_result(XD_DISC_OK);
}

XdDiscResult xd_ciso_read(struct XdDiscState *state, uint64_t offset, size_t length, void *dest)
{
    unsigned char *window = malloc(length);
    if (window == NULL) {
        return xd_disc_result(XD_DISC_OUT_OF_MEMORY);
    }
    XdDiscResult result = xd_disc_result(XD_DISC_OK);
    for (size_t done = 0; done < length;) {
        uint64_t position = offset + (uint64_t)done;
        XdDiscCoverage area = xd_ciso_coverage(state, position);
        size_t left = length - done;
        size_t span = area.length < (uint64_t)left ? (size_t)area.length : left;
        if (area.kind == XD_DISC_VIRTUAL_ZERO) {
            memset(window + done, 0, span);
        } else {
            result = read_present(state, position, window + done, span);
            if (result.code != XD_DISC_OK) {
                break;
            }
        }
        done += span;
    }
    if (result.code == XD_DISC_OK) {
        /* Even a window consisting only of holes revalidates the source
         * before exposing its synthesized bytes.
         */
        result = xd_disc_from_source(xd_source_check(&state->source, false));
        if (result.code == XD_DISC_OK) {
            memcpy(dest, window, length);
        }
    }
    free(window);
    return result;
}
