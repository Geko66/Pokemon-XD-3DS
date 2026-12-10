/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
#include "xd_gc_internal.h"
#include "core/xd_binary_reader.h"

#include <stdlib.h>
#include <string.h>

enum {
    BOOT_SIZE = 0x440,
    BI2_SIZE = 0x2000,
    BI2_REGION = 0x18,
    APP_OFFSET = BOOT_SIZE + BI2_SIZE,
    APP_HEADER_SIZE = 0x20,
    APP_LENGTHS = 0x14,
    DOL_HEADER_SIZE = 0x100,
    DOL_LENGTHS = 0x90,
    DOL_SECTIONS = 18
};

_Static_assert(XD_GC_NOMINAL_SIZE == UINT64_C(1459978240), "nominal GameCube size");
_Static_assert(XD_GC_NOMINAL_SIZE / XD_GC_BLOCK_SIZE == 696 &&
               XD_GC_NOMINAL_SIZE % XD_GC_BLOCK_SIZE == 360448, "GameCube block geometry");
_Static_assert((uint64_t)XD_GC_BLOCK_COUNT * XD_GC_BLOCK_SIZE - XD_GC_NOMINAL_SIZE == 1736704,
               "rounded final slot");
_Static_assert(XD_GC_PROTECTED_MAX == DOL_SECTIONS + 5, "protected range capacity");

struct XdGcState {
    XdDisc disc;
    XdGcInfo info;
    XdFst fst;
};

XdGcResult xd_gc_result(XdGcCode code)
{
    return (XdGcResult){.code = code};
}

XdGcResult xd_gc_from_disc(XdDiscResult result)
{
    if (result.code == XD_DISC_OK) {
        return xd_gc_result(XD_GC_OK);
    }
    return (XdGcResult){.code = XD_GC_DISC_ERROR, .disc_error = result};
}

bool xd_gc_fits(XdGcRange range, uint64_t limit)
{
    return range.offset <= limit && range.size <= limit - range.offset;
}

bool xd_gc_intersects(XdGcRange left, XdGcRange right)
{
    if (left.size == 0 || right.size == 0) {
        return false;
    }
    return left.offset <= right.offset ? right.offset - left.offset < left.size
                                       : left.offset - right.offset < right.size;
}

XdFstCoverage xd_gc_range_coverage(const XdGcLayout *layout, XdGcRange range)
{
    if (range.size == 0) {
        return XD_FST_NO_PAYLOAD;
    }
    if (!layout->ciso) {
        return XD_FST_STORED;
    }
    /* The caller has already checked that the positive range fits. */
    size_t first = (size_t)(range.offset / XD_GC_BLOCK_SIZE);
    size_t end = (size_t)((range.offset + range.size - 1) / XD_GC_BLOCK_SIZE) + 1u;
    size_t omitted = (size_t)(layout->omitted[end] - layout->omitted[first]);
    if (omitted == 0) {
        return XD_FST_STORED;
    }
    return omitted == end - first ? XD_FST_VIRTUAL_ZERO : XD_FST_MIXED;
}

static XdGcRegion id_region(const unsigned char id[6])
{
    static const struct {
        unsigned char id[6];
        XdGcRegion region;
    } known[] = {
        {{'G', 'X', 'X', 'P', '0', '1'}, XD_GC_REGION_EUROPE},
        {{'G', 'X', 'X', 'E', '0', '1'}, XD_GC_REGION_USA},
        {{'G', 'X', 'X', 'J', '0', '1'}, XD_GC_REGION_JAPAN}
    };
    for (size_t i = 0; i < sizeof(known) / sizeof(known[0]); ++i) {
        if (memcmp(id, known[i].id, sizeof(known[i].id)) == 0) {
            return known[i].region;
        }
    }
    return XD_GC_REGION_UNKNOWN;
}

static XdGcRegion bi2_region(uint32_t code)
{
    switch (code) {
    case 0:
        return XD_GC_REGION_JAPAN;
    case 1:
        return XD_GC_REGION_USA;
    case 2:
        return XD_GC_REGION_EUROPE;
    default:
        return XD_GC_REGION_UNKNOWN;
    }
}

static XdGcResult read_header(XdDisc *disc, XdGcHeader *out)
{
    unsigned char bytes[BOOT_SIZE];
    XdGcResult result = xd_gc_from_disc(xd_disc_read_exact(disc, 0, sizeof(bytes), bytes, sizeof(bytes)));
    if (result.code != XD_GC_OK) {
        return result;
    }
    XdGcHeader header = {0};
    XdBinaryReader reader;
    if (!xd_binary_reader_init(&reader, bytes, sizeof(bytes)) ||
        !xd_binary_reader_copy(&reader, header.disc_id, sizeof(header.disc_id), sizeof(header.disc_id)) ||
        !xd_binary_reader_read_u8(&reader, &header.disc_number) ||
        !xd_binary_reader_read_u8(&reader, &header.revision) ||
        !xd_binary_reader_seek(&reader, 0x18) ||
        !xd_binary_reader_read_u32_be(&reader, &header.wii_magic) ||
        !xd_binary_reader_read_u32_be(&reader, &header.gamecube_magic)) {
        return xd_gc_result(XD_GC_MALFORMED);
    }
    bool wii = header.wii_magic == UINT32_C(0x5d1c9ea3);
    bool gamecube = header.gamecube_magic == UINT32_C(0xc2339f3d);
    if (wii) {
        return xd_gc_result(gamecube ? XD_GC_AMBIGUOUS_LAYOUT : XD_GC_UNSUPPORTED);
    }
    if (!gamecube) {
        return xd_gc_result(XD_GC_UNRECOGNIZED);
    }
    if (!xd_binary_reader_copy(&reader, header.title, sizeof(header.title), sizeof(header.title)) ||
        !xd_binary_reader_seek(&reader, 0x420) ||
        !xd_binary_reader_read_u32_be(&reader, &header.dol_offset) ||
        !xd_binary_reader_read_u32_be(&reader, &header.fst_offset) ||
        !xd_binary_reader_read_u32_be(&reader, &header.fst_size) ||
        !xd_binary_reader_read_u32_be(&reader, &header.fst_max_size)) {
        return xd_gc_result(XD_GC_MALFORMED);
    }
    const unsigned char *terminator = memchr(header.title, 0, sizeof(header.title));
    header.title_terminated = terminator != NULL;
    header.title_length = terminator == NULL ? sizeof(header.title) : (size_t)(terminator - header.title);
    header.region = id_region(header.disc_id);
    header.edition = XD_GC_UNKNOWN_ID;
    if (header.region != XD_GC_REGION_UNKNOWN) {
        header.edition = header.revision == 0 ? XD_GC_RECOGNIZED_EDITION : XD_GC_UNSUPPORTED_REVISION;
    }
    *out = header;
    return xd_gc_result(XD_GC_OK);
}

XdGcResult xd_gc_read_header(XdDisc *disc, XdGcHeader *out)
{
    if (disc == NULL || out == NULL) {
        return xd_gc_result(XD_GC_INVALID_ARGUMENT);
    }
    XdDiscInfo info;
    XdGcResult result = xd_gc_from_disc(xd_disc_info(disc, &info));
    if (result.code != XD_GC_OK) {
        return result;
    }
    if (info.logical_size < BOOT_SIZE) {
        return xd_gc_result(XD_GC_MALFORMED);
    }
    for (uint64_t offset = 0; offset < BOOT_SIZE;) {
        XdDiscCoverage coverage;
        result = xd_gc_from_disc(xd_disc_coverage(disc, offset, &coverage));
        if (result.code != XD_GC_OK) {
            return result;
        }
        if (coverage.kind != XD_DISC_STORED || coverage.length == 0) {
            return xd_gc_result(XD_GC_MISSING_METADATA);
        }
        offset += coverage.length < BOOT_SIZE - offset ? coverage.length : BOOT_SIZE - offset;
    }
    return read_header(disc, out);
}

static XdGcResult read_coverage(XdDisc *disc, const XdDiscInfo *info, XdGcLayout *layout)
{
    if (info->logical_size != XD_GC_NOMINAL_SIZE) {
        return xd_gc_result(XD_GC_UNSUPPORTED);
    }
    if (info->format == XD_DISC_ISO) {
        return xd_gc_result(XD_GC_OK);
    }
    if (info->block_size != XD_GC_BLOCK_SIZE) {
        return xd_gc_result(XD_GC_UNSUPPORTED);
    }
    layout->ciso = true;
    for (size_t i = 0; i < XD_GC_BLOCK_COUNT; ++i) {
        uint64_t offset = (uint64_t)i * XD_GC_BLOCK_SIZE;
        XdDiscCoverage coverage;
        XdGcResult result = xd_gc_from_disc(xd_disc_coverage(disc, offset, &coverage));
        if (result.code != XD_GC_OK) {
            return result;
        }
        uint64_t remaining = XD_GC_NOMINAL_SIZE - offset;
        uint64_t expected = remaining < XD_GC_BLOCK_SIZE ? remaining : XD_GC_BLOCK_SIZE;
        if (coverage.length != expected) {
            return xd_gc_result(XD_GC_AMBIGUOUS_LAYOUT);
        }
        layout->omitted[i + 1] = (uint16_t)(layout->omitted[i] + (coverage.kind == XD_DISC_VIRTUAL_ZERO));
    }
    /* The selected profile needs evidence of the final logical slot. An
     * omitted tail is indistinguishable here from certain reduced layouts.
     */
    if (layout->omitted[XD_GC_BLOCK_COUNT] != layout->omitted[XD_GC_BLOCK_COUNT - 1]) {
        return xd_gc_result(XD_GC_AMBIGUOUS_LAYOUT);
    }
    return xd_gc_result(XD_GC_OK);
}

static XdGcResult protect(XdGcLayout *layout, XdGcRange range)
{
    if (!xd_gc_fits(range, XD_GC_NOMINAL_SIZE)) {
        return xd_gc_result(XD_GC_MALFORMED);
    }
    for (size_t i = 0; i < layout->protected_count; ++i) {
        if (xd_gc_intersects(range, layout->protected_ranges[i])) {
            return xd_gc_result(XD_GC_AMBIGUOUS_LAYOUT);
        }
    }
    if (xd_gc_range_coverage(layout, range) != XD_FST_STORED) {
        return xd_gc_result(XD_GC_MISSING_METADATA);
    }
    if (layout->protected_count == XD_GC_PROTECTED_MAX) {
        return xd_gc_result(XD_GC_LIMIT_EXCEEDED);
    }
    layout->protected_ranges[layout->protected_count++] = range;
    return xd_gc_result(XD_GC_OK);
}

static XdGcResult protect_header_ranges(XdGcInfo *info, XdGcLayout *layout)
{
    XdGcRange ranges[] = {info->boot, info->bi2, info->fst,
                          {info->header.dol_offset, DOL_HEADER_SIZE}};
    for (size_t i = 0; i < sizeof(ranges) / sizeof(ranges[0]); ++i) {
        XdGcResult result = protect(layout, ranges[i]);
        if (result.code != XD_GC_OK) {
            return result;
        }
    }
    return xd_gc_result(XD_GC_OK);
}

static XdGcResult read_boot_metadata(XdDisc *disc, XdGcInfo *info, XdGcLayout *layout)
{
    unsigned char region[4];
    XdGcResult result = xd_gc_from_disc(xd_disc_read_exact(
        disc, info->bi2.offset + BI2_REGION, sizeof(region), region, sizeof(region)));
    if (result.code != XD_GC_OK) {
        return result;
    }
    XdBinaryReader reader;
    if (!xd_binary_reader_init(&reader, region, sizeof(region)) ||
        !xd_binary_reader_read_u32_be(&reader, &info->bi2_region_code)) {
        return xd_gc_result(XD_GC_MALFORMED);
    }
    info->bi2_region = bi2_region(info->bi2_region_code);
    info->bi2_matches_id = info->bi2_region != XD_GC_REGION_UNKNOWN &&
                           info->bi2_region == info->header.region;
    result = protect(layout, (XdGcRange){APP_OFFSET, APP_HEADER_SIZE});
    if (result.code != XD_GC_OK) {
        return result;
    }
    unsigned char app[APP_HEADER_SIZE];
    result = xd_gc_from_disc(xd_disc_read_exact(disc, APP_OFFSET, sizeof(app), app, sizeof(app)));
    if (result.code != XD_GC_OK) {
        return result;
    }
    uint32_t program, trailer;
    if (!xd_binary_reader_init(&reader, app, sizeof(app)) ||
        !xd_binary_reader_seek(&reader, APP_LENGTHS) ||
        !xd_binary_reader_read_u32_be(&reader, &program) ||
        !xd_binary_reader_read_u32_be(&reader, &trailer)) {
        return xd_gc_result(XD_GC_MALFORMED);
    }
    /* Both lengths are u32; their widened sum and the header fit u64. */
    uint64_t body = (uint64_t)program + trailer;
    info->apploader = (XdGcRange){APP_OFFSET, APP_HEADER_SIZE + body};
    if (body != 0) {
        /* Replace the last protected range (the app header) by its extent. */
        --layout->protected_count;
        return protect(layout, info->apploader);
    }
    return xd_gc_result(XD_GC_OK);
}

static XdGcResult read_dol_ranges(XdDisc *disc, XdGcInfo *info, XdGcLayout *layout)
{
    uint64_t base = info->header.dol_offset;
    unsigned char header[DOL_HEADER_SIZE];
    XdGcResult result = xd_gc_from_disc(xd_disc_read_exact(disc, base, sizeof(header), header, sizeof(header)));
    if (result.code != XD_GC_OK) {
        return result;
    }
    XdBinaryReader offsets, sizes;
    if (!xd_binary_reader_init(&offsets, header, sizeof(header)) ||
        !xd_binary_reader_init(&sizes, header, sizeof(header)) ||
        !xd_binary_reader_seek(&sizes, DOL_LENGTHS)) {
        return xd_gc_result(XD_GC_MALFORMED);
    }
    uint64_t end = base + DOL_HEADER_SIZE;
    for (size_t i = 0; i < DOL_SECTIONS; ++i) {
        uint32_t offset, size;
        if (!xd_binary_reader_read_u32_be(&offsets, &offset) ||
            !xd_binary_reader_read_u32_be(&sizes, &size)) {
            return xd_gc_result(XD_GC_MALFORMED);
        }
        if (size == 0) {
            continue;  /* Inactive header slot. */
        }
        /* base and offset are u32; the absolute start fits u64. */
        XdGcRange range = {base + offset, size};
        if (offset < DOL_HEADER_SIZE) {
            return xd_gc_result(XD_GC_AMBIGUOUS_LAYOUT);
        }
        result = protect(layout, range);
        if (result.code != XD_GC_OK) {
            return result;
        }
        if (range.offset + range.size > end) {
            end = range.offset + range.size;
        }
    }
    info->dol = (XdGcRange){base, end - base};
    return xd_gc_result(XD_GC_OK);
}

static XdGcResult validate_image(struct XdGcState *state, const XdFstLimits *limits)
{
    XdGcInfo *info = &state->info;
    XdGcResult result = xd_gc_read_header(&state->disc, &info->header);
    if (result.code != XD_GC_OK) {
        return result;
    }
    result = xd_gc_from_disc(xd_disc_info(&state->disc, &info->disc));
    if (result.code != XD_GC_OK) {
        return result;
    }
    XdGcLayout layout = {0};
    result = read_coverage(&state->disc, &info->disc, &layout);
    if (result.code != XD_GC_OK) {
        return result;
    }
    if (info->header.fst_size < 12 || info->header.fst_max_size < info->header.fst_size) {
        return xd_gc_result(XD_GC_MALFORMED);
    }
    if (info->header.fst_size > limits->table_bytes) {
        return xd_gc_result(XD_GC_LIMIT_EXCEEDED);
    }
    info->boot = (XdGcRange){0, BOOT_SIZE};
    info->bi2 = (XdGcRange){BOOT_SIZE, BI2_SIZE};
    info->fst = (XdGcRange){info->header.fst_offset, info->header.fst_size};
    result = protect_header_ranges(info, &layout);
    if (result.code == XD_GC_OK) {
        result = read_boot_metadata(&state->disc, info, &layout);
    }
    if (result.code == XD_GC_OK) {
        result = read_dol_ranges(&state->disc, info, &layout);
    }
    if (result.code == XD_GC_OK) {
        result = xd_fst_load(&state->fst, &state->disc, info, &layout, limits);
    }
    if (result.code == XD_GC_OK) {
        result = xd_gc_from_disc(xd_disc_check(&state->disc, false));
    }
    return result;
}

void xd_gc_init(XdGcImage *image)
{
    if (image != NULL) {
        image->state = NULL;
    }
}

void xd_gc_close(XdGcImage *image)
{
    if (image != NULL && image->state != NULL) {
        xd_fst_close(&image->state->fst);
        xd_disc_close(&image->state->disc);
        free(image->state);
        image->state = NULL;
    }
}

static bool limits_valid(const XdFstLimits *limits)
{
    return limits->table_bytes > 0 && limits->table_bytes <= XD_FST_MAX_BYTES &&
           limits->entries > 0 && limits->entries <= XD_FST_MAX_ENTRIES &&
           limits->directory_depth > 0 && limits->directory_depth <= XD_FST_MAX_DEPTH &&
           limits->name_scan_bytes > 0 && limits->name_scan_bytes <= XD_FST_MAX_NAME_SCAN;
}

XdGcResult xd_gc_open(XdGcImage *image, const XdSourcePath *path, XdSourceProfile profile,
                      XdDiscFormat format, const XdFstLimits *limits)
{
    if (image == NULL || path == NULL) {
        return xd_gc_result(XD_GC_INVALID_ARGUMENT);
    }
    if (image->state != NULL) {
        return xd_gc_result(XD_GC_BAD_STATE);
    }
    static const XdFstLimits defaults = XD_FST_LIMITS_DEFAULT;
    const XdFstLimits *policy = limits == NULL ? &defaults : limits;
    if (!limits_valid(policy)) {
        return xd_gc_result(XD_GC_INVALID_ARGUMENT);
    }
    XdGcImage local = {calloc(1, sizeof(*local.state))};
    if (local.state == NULL) {
        return xd_gc_result(XD_GC_OUT_OF_MEMORY);
    }
    xd_disc_init(&local.state->disc);
    local.state->info.nominal_size = XD_GC_NOMINAL_SIZE;
    local.state->info.requested_ciso_size = format == XD_DISC_ISO ? XD_DISC_SIZE_UNSPECIFIED
                                                                : XD_GC_NOMINAL_SIZE;
    XdGcResult result = xd_gc_from_disc(xd_disc_open(
        &local.state->disc, path, profile, format, local.state->info.requested_ciso_size));
    if (result.code == XD_GC_OK) {
        result = validate_image(local.state, policy);
    }
    if (result.code == XD_GC_OK) {
        image->state = local.state;
    } else {
        xd_gc_close(&local);
    }
    return result;
}

XdGcResult xd_gc_check(XdGcImage *image, bool require_stable)
{
    if (image == NULL) {
        return xd_gc_result(XD_GC_INVALID_ARGUMENT);
    }
    if (image->state == NULL) {
        return xd_gc_result(XD_GC_BAD_STATE);
    }
    return xd_gc_from_disc(xd_disc_check(&image->state->disc, require_stable));
}

XdGcResult xd_gc_info(XdGcImage *image, XdGcInfo *out)
{
    if (out == NULL) {
        return xd_gc_result(XD_GC_INVALID_ARGUMENT);
    }
    XdGcResult result = xd_gc_check(image, false);
    if (result.code == XD_GC_OK) {
        *out = image->state->info;
    }
    return result;
}

XdGcResult xd_gc_entry(XdGcImage *image, uint32_t index, XdFstEntry *out)
{
    if (out == NULL) {
        return xd_gc_result(XD_GC_INVALID_ARGUMENT);
    }
    XdGcResult result = xd_gc_check(image, false);
    if (result.code != XD_GC_OK) {
        return result;
    }
    if (index >= image->state->info.counts.entries) {
        return xd_gc_result(XD_GC_OUT_OF_RANGE);
    }
    *out = image->state->fst.entries[index];
    return result;
}
