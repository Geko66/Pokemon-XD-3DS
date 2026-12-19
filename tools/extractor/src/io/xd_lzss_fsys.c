/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
#include "xd_lzss_fsys.h"
#include "xd_lzss_internal.h"

#include <string.h>

#define INPUT_WINDOW_SIZE 4096u

typedef struct MemberInput {
    XdDisc *disc;
    uint64_t base;
    uint32_t length;
    uint32_t window_start;
    uint32_t window_length;
    XdDiscResult error;
    unsigned char window[INPUT_WINDOW_SIZE];
} MemberInput;

static bool read_member(void *context, uint32_t offset, unsigned char *bytes, size_t count)
{
    MemberInput *input = context;
    if (offset >= input->window_start) {
        uint32_t relative = offset - input->window_start;
        if (relative <= input->window_length && count <= input->window_length - relative) {
            memcpy(bytes, input->window + relative, count);
            return true;
        }
    }
    /* Read only the header until its sizes and the limits have been checked. */
    uint32_t available = input->length - offset;
    uint32_t window = offset == 0 ? XD_LZSS_HEADER_SIZE : INPUT_WINDOW_SIZE;
    uint32_t length = available < window ? available : window;
    input->error = xd_disc_read_exact(input->disc, input->base + offset, length,
                                      input->window, sizeof input->window);
    if (input->error.code != XD_DISC_OK) {
        return false;
    }
    input->window_start = offset;
    input->window_length = length;
    memcpy(bytes, input->window, count);
    return true;
}

XdLzssFsysResult xd_lzss_decode_member(XdFsys *fsys, XdDisc *disc, uint32_t index,
                                     bool require_stable, XdLzssSink sink,
                                     XdLzssLimits limits)
{
    XdLzssFsysResult result = {0};
    if (fsys == NULL || disc == NULL) {
        result.code = XD_LZSS_FSYS_INVALID_ARGUMENT;
        return result;
    }
    result.fsys_error = xd_fsys_check(fsys, require_stable);
    if (result.fsys_error.code != XD_FSYS_OK) {
        result.code = XD_LZSS_FSYS_VIEW_ERROR;
        return result;
    }
    XdFsysMember member;
    result.fsys_error = xd_fsys_member(fsys, index, &member);
    if (result.fsys_error.code != XD_FSYS_OK) {
        result.code = XD_LZSS_FSYS_VIEW_ERROR;
        return result;
    }
    if (member.compression != XD_FSYS_LZSS) {
        result.code = XD_LZSS_FSYS_NOT_LZSS;
        return result;
    }
    if (member.coverage != XD_FSYS_STORED) {
        result.code = XD_LZSS_FSYS_NOT_STORED;
        return result;
    }
    if (member.stored_size > UINT64_MAX - member.disc_offset) {
        result.code = XD_LZSS_FSYS_DISC_ERROR;
        result.disc_error.code = XD_DISC_OVERFLOW;
        return result;
    }
    MemberInput input = {.disc = disc, .base = member.disc_offset, .length = member.stored_size};
    XdLzssHeader expected = {member.expanded_size, member.stored_size, member.lzss_reserved};
    result.decode = xd_lzss_decode_reader(read_member, &input, member.stored_size,
                                         sink, limits, &expected);
    result.disc_error = input.error;
    result.fsys_error = xd_fsys_check(fsys, require_stable);
    if (result.fsys_error.code != XD_FSYS_OK) {
        result.code = XD_LZSS_FSYS_VIEW_ERROR;
    } else if (result.disc_error.code != XD_DISC_OK) {
        result.code = XD_LZSS_FSYS_DISC_ERROR;
    } else if (result.decode.code != XD_LZSS_OK) {
        result.code = XD_LZSS_FSYS_DECODE_ERROR;
    }
    return result;
}
