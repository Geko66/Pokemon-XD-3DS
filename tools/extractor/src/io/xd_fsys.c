/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
#include "xd_fsys.h"
#include "core/xd_binary_reader.h"

#include <stdlib.h>
#include <string.h>

#define WORD_SIZE 4u
#define LZSS_HEADER_SIZE 16u
#define COMPRESSED_FLAG UINT32_C(0x80000000)

typedef struct Interval {
    uint32_t first;
    uint32_t end;
    uint32_t index;
} Interval;

struct XdFsysState {
    XdDisc *disc;
    XdFsysInfo info;
    XdFsysMember *members;
    unsigned char *names;
};

static XdFsysResult result(XdFsysCode code)
{
    return (XdFsysResult){.code = code};
}

static XdFsysResult from_disc(XdDiscResult disc)
{
    return (XdFsysResult){
        .code = disc.code == XD_DISC_OK ? XD_FSYS_OK : XD_FSYS_DISC_ERROR,
        .disc_error = disc
    };
}

/* All offsets passed here select a complete field in a bounded buffer. */
static uint32_t word(const unsigned char *bytes, size_t size, size_t offset)
{
    XdBinaryReader reader;
    uint32_t value = 0;
    (void)xd_binary_reader_init(&reader, bytes, size);
    (void)xd_binary_reader_seek(&reader, offset);
    (void)xd_binary_reader_read_u32_be(&reader, &value);
    return value;
}

static XdFsysResult range_coverage(const struct XdFsysState *state, uint32_t offset,
                                   uint32_t length, XdFsysCoverage *out)
{
    if (offset > state->info.declared_size || length > state->info.declared_size - offset) {
        return result(XD_FSYS_OUT_OF_RANGE);
    }
    XdFsysCoverage classification = XD_FSYS_EMPTY;
    while (length != 0) {
        XdDiscCoverage coverage;
        XdDiscResult disc = xd_disc_coverage(state->disc, state->info.disc_offset + offset,
                                              &coverage);
        if (disc.code != XD_DISC_OK) {
            return from_disc(disc);
        }
        XdFsysCoverage portion = coverage.kind == XD_DISC_STORED
            ? XD_FSYS_STORED : XD_FSYS_VIRTUAL_ZERO;
        if (classification == XD_FSYS_EMPTY) {
            classification = portion;
        } else if (classification != portion) {
            classification = XD_FSYS_MIXED;
            break;
        }
        uint32_t step = coverage.length < length ? (uint32_t)coverage.length : length;
        offset += step;
        length -= step;
    }
    *out = classification;
    return result(XD_FSYS_OK);
}

static XdFsysResult read_metadata(const struct XdFsysState *state, uint32_t offset,
                                  uint32_t length, unsigned char *buffer)
{
    XdFsysCoverage coverage;
    XdFsysResult status = range_coverage(state, offset, length, &coverage);
    if (status.code != XD_FSYS_OK || length == 0) {
        return status;
    }
    if (coverage != XD_FSYS_STORED) {
        return result(XD_FSYS_MISSING_METADATA);
    }
    while (length != 0) {
        uint32_t chunk = length > XD_DISC_WINDOW_MAX ? XD_DISC_WINDOW_MAX : length;
        XdDiscResult disc = xd_disc_read_exact(state->disc, state->info.disc_offset + offset,
                                               chunk, buffer, chunk);
        if (disc.code != XD_DISC_OK) {
            return from_disc(disc);
        }
        offset += chunk;
        length -= chunk;
        buffer += chunk;
    }
    return status;
}

static XdFsysResult read_envelope(struct XdFsysState *state, const XdFsysLimits *limits)
{
    XdFsysInfo *info = &state->info;
    XdFsysResult status = read_metadata(state, 0, XD_FSYS_HEADER_SIZE, info->header);
    if (status.code != XD_FSYS_OK) {
        return status;
    }
    if (memcmp(info->header, "FSYS", WORD_SIZE) != 0) {
        return result(XD_FSYS_UNRECOGNIZED);
    }
    uint32_t declared = word(info->header, sizeof(info->header), 0x20);
    if (declared != info->declared_size) {
        return result(declared > info->declared_size ? XD_FSYS_TRUNCATED : XD_FSYS_MALFORMED);
    }
    info->member_count = word(info->header, sizeof(info->header), 0x0c);
    info->table_offset = word(info->header, sizeof(info->header), 0x40);
    info->names_offset = word(info->header, sizeof(info->header), 0x44);
    info->data_offset = word(info->header, sizeof(info->header), 0x48);
    info->data_end = declared - XD_FSYS_FOOTER_SIZE;
    if (info->member_count > limits->max_members) {
        return result(XD_FSYS_LIMIT_EXCEEDED);
    }
    if (info->table_offset < XD_FSYS_HEADER_SIZE || info->table_offset > info->names_offset ||
        info->names_offset > info->data_offset || info->data_offset > info->data_end ||
        info->member_count > (info->names_offset - info->table_offset) / WORD_SIZE) {
        return result(XD_FSYS_MALFORMED);
    }
    status = read_metadata(state, info->data_end, XD_FSYS_FOOTER_SIZE, info->footer);
    if (status.code != XD_FSYS_OK) {
        return status;
    }
    if (memcmp(info->footer + XD_FSYS_FOOTER_SIZE - WORD_SIZE, "FSYS", WORD_SIZE) != 0) {
        return result(XD_FSYS_MALFORMED);
    }
    static const unsigned char known_padding[XD_FSYS_FOOTER_SIZE - WORD_SIZE] = {0};
    if (memcmp(info->footer, known_padding, sizeof(known_padding)) != 0) {
        return result(XD_FSYS_UNSUPPORTED_FOOTER);
    }
    return result(XD_FSYS_OK);
}

/* Iterative merge sort with bounded scratch space. Ties in start need no
 * secondary key: exact aliases have equal ends, all other ties are invalid.
 */
static void sort_intervals(Interval *ranges, Interval *scratch, size_t count)
{
    for (size_t width = 1; width < count; width *= 2) {
        for (size_t start = 0; start < count; start += 2 * width) {
            size_t middle = count - start < width ? count : start + width;
            size_t end = count - middle < width ? count : middle + width;
            size_t left = start;
            size_t right = middle;
            for (size_t index = start; index < end; ++index) {
                if (right == end || (left < middle && ranges[left].first <= ranges[right].first)) {
                    scratch[index] = ranges[left++];
                } else {
                    scratch[index] = ranges[right++];
                }
            }
        }
        memcpy(ranges, scratch, count * sizeof(*ranges));
    }
}

static XdFsysResult locate_descriptors(struct XdFsysState *state,
                                       const unsigned char *table, Interval *ranges,
                                       Interval *scratch)
{
    XdFsysInfo *info = &state->info;
    size_t table_size = (size_t)info->member_count * WORD_SIZE;
    for (uint32_t index = 0; index < info->member_count; ++index) {
        uint32_t offset = word(table, table_size, (size_t)index * WORD_SIZE);
        if (offset < info->names_offset || offset > info->data_offset ||
            XD_FSYS_DESCRIPTOR_PREFIX_SIZE > info->data_offset - offset) {
            return result(XD_FSYS_MALFORMED);
        }
        ranges[index] = (Interval){offset, offset + XD_FSYS_DESCRIPTOR_PREFIX_SIZE, index};
        state->members[index].index = index;
        state->members[index].descriptor_offset = offset;
    }
    sort_intervals(ranges, scratch, info->member_count);
    for (uint32_t index = 1; index < info->member_count; ++index) {
        if (ranges[index].first < ranges[index - 1].end) {
            return result(XD_FSYS_MALFORMED);
        }
    }
    info->names_end = ranges[0].first;
    return result(XD_FSYS_OK);
}

static XdFsysResult decode_name(const struct XdFsysState *state, XdFsysName *name,
                                uint32_t offset, uint32_t limit)
{
    name->offset = offset;
    if (offset == 0) {
        return result(XD_FSYS_OK);
    }
    if (offset < state->info.names_offset || offset >= state->info.names_end) {
        return result(XD_FSYS_MALFORMED);
    }
    uint32_t available = state->info.names_end - offset;
    const unsigned char *bytes = state->names + (offset - state->info.names_offset);
    const unsigned char *end = memchr(bytes, 0, available < limit ? available : limit);
    if (end == NULL) {
        return result(available > limit ? XD_FSYS_LIMIT_EXCEEDED : XD_FSYS_MALFORMED);
    }
    name->bytes = bytes;
    name->length = (size_t)(end - bytes);
    return result(XD_FSYS_OK);
}

static XdFsysResult decode_descriptor(struct XdFsysState *state, XdFsysMember *member,
                                      const XdFsysLimits *limits)
{
    unsigned char *bytes = member->descriptor;
    size_t size = sizeof(member->descriptor);
    XdFsysResult status = read_metadata(state, member->descriptor_offset,
                                        XD_FSYS_DESCRIPTOR_PREFIX_SIZE, bytes);
    if (status.code != XD_FSYS_OK) {
        return status;
    }
    uint32_t identity = word(bytes, size, 0);
    member->id = (uint16_t)(identity >> 16);
    member->type = (uint8_t)(identity >> 8);
    member->residual = (uint8_t)identity;
    member->data_offset = word(bytes, size, 0x04);
    member->expanded_size = word(bytes, size, 0x08);
    member->flags = word(bytes, size, 0x0c);
    member->stored_size = word(bytes, size, 0x14);
    member->type_index = word(bytes, size, 0x20);
    uint32_t end = state->info.data_end;
    if (member->data_offset < state->info.data_offset || member->data_offset > end ||
        member->stored_size > end - member->data_offset) {
        return result(XD_FSYS_OUT_OF_RANGE);
    }
    member->disc_offset = state->info.disc_offset + member->data_offset;
    if (member->stored_size == end - member->data_offset) {
        if (member->stored_size == 0) {
            ++state->info.empty_at_footer;
        } else {
            ++state->info.positive_ends_at_footer;
        }
    }
    status = decode_name(state, &member->name, word(bytes, size, 0x24), limits->max_name_scan);
    if (status.code != XD_FSYS_OK) {
        return status;
    }
    return decode_name(state, &member->alternate_name, word(bytes, size, 0x1c),
                       limits->max_name_scan);
}

static XdFsysResult inspect_compression(const struct XdFsysState *state, XdFsysMember *member)
{
    bool flagged = (member->flags & COMPRESSED_FLAG) != 0;
    if ((!flagged && member->stored_size != member->expanded_size) ||
        (flagged && member->stored_size < WORD_SIZE)) {
        return result(XD_FSYS_COMPRESSION_INCONSISTENT);
    }
    member->compression = flagged ? XD_FSYS_UNKNOWN_COMPRESSION : XD_FSYS_UNCOMPRESSED;
    if (member->stored_size < WORD_SIZE) {
        return result(XD_FSYS_OK);
    }
    unsigned char prefix[LZSS_HEADER_SIZE];
    XdFsysResult status = read_metadata(state, member->data_offset, WORD_SIZE, prefix);
    if (status.code == XD_FSYS_MISSING_METADATA) {
        return result(XD_FSYS_OK);
    }
    if (status.code != XD_FSYS_OK) {
        return status;
    }
    member->prefix_sampled = true;
    member->has_lzss_magic = memcmp(prefix, "LZSS", WORD_SIZE) == 0;
    if (!flagged || !member->has_lzss_magic) {
        return result(XD_FSYS_OK);
    }
    if (member->stored_size < LZSS_HEADER_SIZE) {
        return result(XD_FSYS_COMPRESSION_INCONSISTENT);
    }
    status = read_metadata(state, member->data_offset + WORD_SIZE,
                           LZSS_HEADER_SIZE - WORD_SIZE, prefix + WORD_SIZE);
    if (status.code != XD_FSYS_OK) {
        return status;
    }
    if (member->expanded_size != word(prefix, sizeof(prefix), 0x04) ||
        member->stored_size != word(prefix, sizeof(prefix), 0x08)) {
        return result(XD_FSYS_COMPRESSION_INCONSISTENT);
    }
    member->compression = XD_FSYS_LZSS;
    member->lzss_reserved = word(prefix, sizeof(prefix), 0x0c);
    return result(XD_FSYS_OK);
}

static XdFsysResult inspect_members(struct XdFsysState *state, const XdFsysLimits *limits,
                                    Interval *ranges, Interval *scratch)
{
    size_t positive = 0;
    for (uint32_t index = 0; index < state->info.member_count; ++index) {
        XdFsysMember *member = &state->members[index];
        XdFsysResult status = decode_descriptor(state, member, limits);
        if (status.code != XD_FSYS_OK) {
            return status;
        }
        if (member->stored_size != 0) {
            ranges[positive++] = (Interval){
                member->data_offset, member->data_offset + member->stored_size, index
            };
        }
    }
    sort_intervals(ranges, scratch, positive);
    for (size_t index = 1; index < positive; ++index) {
        Interval previous = ranges[index - 1];
        Interval current = ranges[index];
        if (current.first < previous.end) {
            if (current.first != previous.first || current.end != previous.end) {
                return result(XD_FSYS_MALFORMED);
            }
            state->members[previous.index].range_alias = true;
            state->members[current.index].range_alias = true;
        }
    }
    for (size_t index = 0; index < positive; ++index) {
        Interval current = ranges[index];
        XdFsysMember *member = &state->members[current.index];
        if (index != 0 && current.first == ranges[index - 1].first) {
            member->coverage = state->members[ranges[index - 1].index].coverage;
        } else {
            XdFsysResult status = range_coverage(state, current.first,
                                                 current.end - current.first,
                                                 &member->coverage);
            if (status.code != XD_FSYS_OK) {
                return status;
            }
        }
    }
    for (uint32_t index = 0; index < state->info.member_count; ++index) {
        XdFsysResult status = inspect_compression(state, &state->members[index]);
        if (status.code != XD_FSYS_OK) {
            return status;
        }
    }
    return result(XD_FSYS_OK);
}

static XdFsysResult load_names(struct XdFsysState *state, const XdFsysLimits *limits)
{
    uint32_t length = state->info.names_end - state->info.names_offset;
    if (length == 0) {
        return result(XD_FSYS_OK);
    }
    if (length > limits->max_names_bytes) {
        return result(XD_FSYS_LIMIT_EXCEEDED);
    }
#if SIZE_MAX < UINT32_MAX
    if (length > SIZE_MAX) {
        return result(XD_FSYS_OVERFLOW);
    }
#endif
    state->names = malloc((size_t)length);
    if (state->names == NULL) {
        return result(XD_FSYS_OUT_OF_MEMORY);
    }
    return read_metadata(state, state->info.names_offset, length, state->names);
}

static bool allocation_size(uintmax_t count, size_t width, size_t *bytes)
{
    if (count > SIZE_MAX / width) {
        return false;
    }
    *bytes = (size_t)count * width;
    return true;
}

static XdFsysResult load_members(struct XdFsysState *state, const XdFsysLimits *limits)
{
    uint32_t count = state->info.member_count;
    if (count == 0) {
        state->info.names_end = state->info.names_offset;
        return result(XD_FSYS_OK);
    }
    size_t members_size;
    size_t intervals_size;
    size_t table_size;
    /* Interval allocation also bounds the advances during merge sort. */
    if (!allocation_size(count, sizeof(XdFsysMember), &members_size) ||
        !allocation_size(count, sizeof(Interval), &intervals_size) ||
        !allocation_size(count, WORD_SIZE, &table_size)) {
        return result(XD_FSYS_OVERFLOW);
    }
    unsigned char *table = malloc(table_size);
    Interval *ranges = malloc(intervals_size);
    Interval *scratch = malloc(intervals_size);
    state->members = calloc(1, members_size);
    XdFsysResult status = result(XD_FSYS_OUT_OF_MEMORY);
    if (table != NULL && ranges != NULL && scratch != NULL && state->members != NULL) {
        status = read_metadata(state, state->info.table_offset, (uint32_t)table_size, table);
        if (status.code == XD_FSYS_OK) {
            status = locate_descriptors(state, table, ranges, scratch);
        }
        if (status.code == XD_FSYS_OK) {
            status = load_names(state, limits);
        }
        if (status.code == XD_FSYS_OK) {
            status = inspect_members(state, limits, ranges, scratch);
        }
    }
    free(scratch);
    free(ranges);
    free(table);
    return status;
}

void xd_fsys_init(XdFsys *fsys)
{
    if (fsys != NULL) {
        fsys->state = NULL;
    }
}

void xd_fsys_close(XdFsys *fsys)
{
    if (fsys != NULL && fsys->state != NULL) {
        free(fsys->state->names);
        free(fsys->state->members);
        free(fsys->state);
        fsys->state = NULL;
    }
}

XdFsysResult xd_fsys_open(XdFsys *fsys, XdDisc *disc, uint64_t offset,
                          uint64_t length, const XdFsysLimits *limits)
{
    static const XdFsysLimits defaults = XD_FSYS_LIMITS_DEFAULT;
    if (fsys == NULL || disc == NULL) {
        return result(XD_FSYS_INVALID_ARGUMENT);
    }
    if (fsys->state != NULL) {
        return result(XD_FSYS_BAD_STATE);
    }
    if (limits == NULL) {
        limits = &defaults;
    }
    if (limits->max_members == 0 || limits->max_members > defaults.max_members ||
        limits->max_names_bytes == 0 || limits->max_names_bytes > defaults.max_names_bytes ||
        limits->max_name_scan == 0 || limits->max_name_scan > defaults.max_name_scan) {
        return result(XD_FSYS_INVALID_ARGUMENT);
    }
    if (length > UINT64_MAX - offset) {
        return result(XD_FSYS_OVERFLOW);
    }
    XdDiscInfo disc_info;
    XdDiscResult disc_status = xd_disc_info(disc, &disc_info);
    if (disc_status.code != XD_DISC_OK) {
        return from_disc(disc_status);
    }
    if (offset > disc_info.logical_size || length > disc_info.logical_size - offset) {
        return result(XD_FSYS_OUT_OF_RANGE);
    }
    if (length < XD_FSYS_HEADER_SIZE + XD_FSYS_FOOTER_SIZE) {
        return result(XD_FSYS_TRUNCATED);
    }
    if (length > UINT32_MAX) {
        return result(XD_FSYS_OUT_OF_RANGE);
    }
    XdFsys pending = {calloc(1, sizeof(*pending.state))};
    if (pending.state == NULL) {
        return result(XD_FSYS_OUT_OF_MEMORY);
    }
    pending.state->disc = disc;
    pending.state->info.disc_offset = offset;
    pending.state->info.declared_size = (uint32_t)length;
    pending.state->info.assurance = disc_info.source.assurance;
    XdFsysResult status = read_envelope(pending.state, limits);
    if (status.code == XD_FSYS_OK) {
        status = load_members(pending.state, limits);
    }
    if (status.code != XD_FSYS_DISC_ERROR) {
        disc_status = xd_disc_check(disc, false);
        if (disc_status.code != XD_DISC_OK) {
            status = from_disc(disc_status);
        }
    }
    if (status.code != XD_FSYS_OK) {
        xd_fsys_close(&pending);
        return status;
    }
    fsys->state = pending.state;
    return status;
}

XdFsysResult xd_fsys_check(XdFsys *fsys, bool require_stable)
{
    if (fsys == NULL) {
        return result(XD_FSYS_INVALID_ARGUMENT);
    }
    if (fsys->state == NULL) {
        return result(XD_FSYS_BAD_STATE);
    }
    return from_disc(xd_disc_check(fsys->state->disc, require_stable));
}

XdFsysResult xd_fsys_info(XdFsys *fsys, XdFsysInfo *out)
{
    if (out == NULL) {
        return result(XD_FSYS_INVALID_ARGUMENT);
    }
    XdFsysResult status = xd_fsys_check(fsys, false);
    if (status.code == XD_FSYS_OK) {
        *out = fsys->state->info;
    }
    return status;
}

XdFsysResult xd_fsys_member(XdFsys *fsys, uint32_t index, XdFsysMember *out)
{
    if (out == NULL) {
        return result(XD_FSYS_INVALID_ARGUMENT);
    }
    XdFsysResult status = xd_fsys_check(fsys, false);
    if (status.code == XD_FSYS_OK) {
        if (index >= fsys->state->info.member_count) {
            return result(XD_FSYS_OUT_OF_RANGE);
        }
        *out = fsys->state->members[index];
    }
    return status;
}
