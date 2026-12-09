/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
#include "xd_disc_internal.h"
#include "core/xd_binary_reader.h"

#include <string.h>

enum {
    NKIT_TAG_SIZE = 8,
    NKIT_PREAMBLE_SIZE = 12,
    NKIT_HEADER_SIZE = 0x44,
    NKIT_OBSERVED_FLAGS = 0x005f
};

static const char nkit_v2[] = "NKIT  v2";

bool xd_nkit_padding_hint(const XdCisoMap *map, size_t index)
{
    size_t byte = index / 8;
    unsigned int bit = 7u - (unsigned int)(index % 8);
    return byte < sizeof(map->padding) && ((unsigned int)map->padding[byte] & (1u << bit)) != 0;
}

static XdDiscResult describe(struct XdDiscState *state, XdDiscSuffix suffix)
{
    state->info.suffix = suffix;
    return xd_disc_result(XD_DISC_OK);
}

static bool read_preamble(XdBinaryReader *reader, const unsigned char *bytes,
                          size_t size, uint16_t *header_size, uint16_t *flags)
{
    return xd_binary_reader_init(reader, bytes, size) &&
           xd_binary_reader_skip(reader, NKIT_TAG_SIZE) &&
           xd_binary_reader_read_u16_be(reader, header_size) &&
           xd_binary_reader_read_u16_be(reader, flags);
}

static bool decode_supported(const unsigned char *bytes, size_t size, XdDiscNKitInfo *info,
                             XdCisoMap *map)
{
    XdBinaryReader reader;
    if (memcmp(bytes, nkit_v2, NKIT_TAG_SIZE) != 0 ||
        !read_preamble(&reader, bytes, size, &info->header_size, &info->flags) ||
        info->header_size != NKIT_HEADER_SIZE || info->flags != NKIT_OBSERVED_FLAGS ||
        !xd_binary_reader_read_u64_be(&reader, &info->declared_size) ||
        !xd_binary_reader_read_u32_be(&reader, &info->declared_crc32) ||
        !xd_binary_reader_copy(&reader, info->declared_md5, sizeof(info->declared_md5),
                               sizeof(info->declared_md5)) ||
        !xd_binary_reader_copy(&reader, info->declared_sha1, sizeof(info->declared_sha1),
                               sizeof(info->declared_sha1)) ||
        !xd_binary_reader_read_u64_be(&reader, &info->declared_xxh64) ||
        !xd_binary_reader_copy(&reader, map->padding, sizeof(map->padding), sizeof(map->padding))) {
        return false;
    }
    info->fields_available = true;
    return true;
}

static bool valid_padding(struct XdDiscState *state)
{
    XdDiscInfo *info = &state->info;
    XdDiscNKitInfo *nkit = &info->nkit;
    uint64_t block = info->block_size;
    uint64_t size = info->logical_size;
    uint64_t logical_blocks = size / block + (size % block != 0 ? 1u : 0u);
    size_t slots = sizeof(state->map->padding) * 8;
    if (nkit->declared_size != size || size == 0 || logical_blocks > (uint64_t)slots) {
        return false;
    }
    uint32_t marked = 0;
    for (size_t i = 0; i < slots; ++i) {
        if (xd_nkit_padding_hint(state->map, i)) {
            if ((uint64_t)i >= logical_blocks || state->map->prefix[i] != state->map->prefix[i + 1]) {
                return false;
            }
            ++marked;
        }
    }
    nkit->padding_marked_blocks = marked;
    nkit->unmarked_omitted_blocks = (uint32_t)logical_blocks - info->blocks_present - marked;
    return true;
}

XdDiscResult xd_nkit_inspect(struct XdDiscState *state)
{
    uint64_t suffix_size = state->info.suffix_size;
    if (suffix_size == 0) {
        return describe(state, XD_DISC_SUFFIX_NONE);
    }
    uint64_t suffix_offset = state->info.mapped_physical_end;
    unsigned char preamble[NKIT_PREAMBLE_SIZE];
    size_t probe_size = suffix_size < sizeof(preamble) ? (size_t)suffix_size : sizeof(preamble);
    XdSourceResult read = xd_source_read_exact(&state->source, suffix_offset, probe_size,
                                               preamble, sizeof(preamble));
    if (read != XD_SOURCE_OK) {
        return xd_disc_from_source(read);
    }
    if (probe_size < NKIT_TAG_SIZE) {
        return describe(state, memcmp(preamble, nkit_v2, probe_size) == 0
                                   ? XD_DISC_SUFFIX_NKIT_TRUNCATED : XD_DISC_SUFFIX_OPAQUE);
    }
    if (memcmp(preamble, nkit_v2, NKIT_TAG_SIZE) != 0) {
        return describe(state, memcmp(preamble, nkit_v2, NKIT_TAG_SIZE - 1) == 0
                                   ? XD_DISC_SUFFIX_NKIT_UNSUPPORTED : XD_DISC_SUFFIX_OPAQUE);
    }
    if (probe_size < sizeof(preamble)) {
        return describe(state, XD_DISC_SUFFIX_NKIT_TRUNCATED);
    }

    XdBinaryReader reader;
    uint16_t header_size;
    uint16_t flags;
    if (!read_preamble(&reader, preamble, sizeof(preamble), &header_size, &flags) ||
        header_size < NKIT_PREAMBLE_SIZE) {
        return describe(state, XD_DISC_SUFFIX_NKIT_INCONSISTENT);
    }
    if (header_size > suffix_size) {
        return describe(state, XD_DISC_SUFFIX_NKIT_TRUNCATED);
    }
    if (flags != NKIT_OBSERVED_FLAGS || state->info.block_size != XD_CISO_MAX_BLOCK) {
        return describe(state, XD_DISC_SUFFIX_NKIT_UNSUPPORTED);
    }
    if (header_size != NKIT_HEADER_SIZE) {
        return describe(state, XD_DISC_SUFFIX_NKIT_INCONSISTENT);
    }
    /* IO-02.1 describes this metadata profile for 2 MiB blocks. The 508
     * bytes index the NKit metadata dimension, not the CISO view length.
     */
    unsigned char bytes[NKIT_HEADER_SIZE + XD_NKIT_V2_MAP_BYTES];
    if (suffix_size < sizeof(bytes)) {
        return describe(state, XD_DISC_SUFFIX_NKIT_TRUNCATED);
    }
    if (suffix_size != sizeof(bytes)) {
        return describe(state, XD_DISC_SUFFIX_NKIT_INCONSISTENT);
    }
    read = xd_source_read_exact(&state->source, suffix_offset, sizeof(bytes), bytes, sizeof(bytes));
    if (read != XD_SOURCE_OK) {
        return xd_disc_from_source(read);
    }
    if (!decode_supported(bytes, sizeof(bytes), &state->info.nkit, state->map) ||
        !valid_padding(state)) {
        return describe(state, XD_DISC_SUFFIX_NKIT_INCONSISTENT);
    }
    return describe(state, XD_DISC_SUFFIX_NKIT_V2);
}
