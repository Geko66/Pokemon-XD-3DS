/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
#include "xd_disc_internal.h"

#include <stdlib.h>
#include <string.h>

void xd_disc_init(XdDisc *disc)
{
    if (disc != NULL) {
        disc->state = NULL;
    }
}

static void destroy(struct XdDiscState *state)
{
    xd_source_close(&state->source);
    free(state->map);
    free(state);
}

void xd_disc_close(XdDisc *disc)
{
    if (disc != NULL && disc->state != NULL) {
        destroy(disc->state);
        disc->state = NULL;
    }
}

static XdDiscResult select_format(struct XdDiscState *state, XdDiscFormat requested,
                                  uint64_t ciso_logical_size)
{
    unsigned char magic[4];
    uint64_t physical_size = state->info.source.size;
    if (physical_size < sizeof(magic)) {
        if (requested == XD_DISC_CISO) {
            return xd_disc_result(XD_DISC_MALFORMED);
        }
        if (requested == XD_DISC_AUTO) {
            return xd_disc_result(XD_DISC_UNKNOWN_FORMAT);
        }
    } else {
        XdSourceResult read = xd_source_read_exact(&state->source, 0, sizeof(magic),
                                                    magic, sizeof(magic));
        if (read != XD_SOURCE_OK) {
            return xd_disc_from_source(read);
        }
        if (memcmp(magic, "CISO", sizeof(magic)) == 0) {
            return requested == XD_DISC_ISO ? xd_disc_result(XD_DISC_FORMAT_MISMATCH)
                                             : xd_ciso_open(state, ciso_logical_size);
        }
        if (requested != XD_DISC_ISO) {
            return xd_disc_result(requested == XD_DISC_AUTO ? XD_DISC_UNKNOWN_FORMAT
                                                            : XD_DISC_FORMAT_MISMATCH);
        }
    }
    state->info.format = XD_DISC_ISO;
    state->info.logical_size = physical_size;
    return xd_disc_result(XD_DISC_OK);
}

XdDiscResult xd_disc_open(XdDisc *disc, const XdSourcePath *path, XdSourceProfile profile,
                          XdDiscFormat requested, uint64_t ciso_logical_size)
{
    if (disc == NULL ||
        (requested != XD_DISC_AUTO && requested != XD_DISC_ISO && requested != XD_DISC_CISO) ||
        (requested == XD_DISC_ISO && ciso_logical_size != XD_DISC_SIZE_UNSPECIFIED)) {
        return xd_disc_result(XD_DISC_INVALID_ARGUMENT);
    }
    if (disc->state != NULL) {
        return xd_disc_result(XD_DISC_BAD_STATE);
    }
    struct XdDiscState *state = calloc(1, sizeof(*state));
    if (state == NULL) {
        return xd_disc_result(XD_DISC_OUT_OF_MEMORY);
    }
    xd_source_init(&state->source);
    XdSourceResult source = xd_source_open(&state->source, path, profile);
    if (source == XD_SOURCE_OK) {
        source = xd_source_info(&state->source, &state->info.source);
    }
    XdDiscResult result = xd_disc_from_source(source);
    if (result.code == XD_DISC_OK) {
        result = select_format(state, requested, ciso_logical_size);
        /* Format decisions depend on the sampled header. A detected source
         * change also takes precedence over a malformed sample.
         */
        source = xd_source_check(&state->source, false);
        if (source != XD_SOURCE_OK) {
            result = xd_disc_from_source(source);
        }
    }
    if (result.code != XD_DISC_OK) {
        destroy(state);
        return result;
    }
    disc->state = state;
    return result;
}

XdDiscResult xd_disc_info(const XdDisc *disc, XdDiscInfo *out)
{
    if (disc == NULL || out == NULL) {
        return xd_disc_result(XD_DISC_INVALID_ARGUMENT);
    }
    if (disc->state == NULL) {
        return xd_disc_result(XD_DISC_BAD_STATE);
    }
    XdSourceInfo source;
    XdSourceResult checked = xd_source_info(&disc->state->source, &source);
    if (checked != XD_SOURCE_OK) {
        return xd_disc_from_source(checked);
    }
    *out = disc->state->info;
    out->source = source;
    return xd_disc_result(XD_DISC_OK);
}

XdDiscResult xd_disc_check(XdDisc *disc, bool require_stable)
{
    if (disc == NULL) {
        return xd_disc_result(XD_DISC_INVALID_ARGUMENT);
    }
    if (disc->state == NULL) {
        return xd_disc_result(XD_DISC_BAD_STATE);
    }
    return xd_disc_from_source(xd_source_check(&disc->state->source, require_stable));
}

XdDiscResult xd_disc_coverage(const XdDisc *disc, uint64_t offset, XdDiscCoverage *out)
{
    if (disc == NULL || out == NULL) {
        return xd_disc_result(XD_DISC_INVALID_ARGUMENT);
    }
    if (disc->state == NULL) {
        return xd_disc_result(XD_DISC_BAD_STATE);
    }
    const struct XdDiscState *state = disc->state;
    XdSourceResult checked = xd_source_info(&state->source, &(XdSourceInfo){0});
    if (checked != XD_SOURCE_OK) {
        return xd_disc_from_source(checked);
    }
    if (offset >= state->info.logical_size) {
        return xd_disc_result(XD_DISC_OUT_OF_RANGE);
    }
    *out = state->info.format == XD_DISC_CISO ? xd_ciso_coverage(state, offset) :
           (XdDiscCoverage){.kind = XD_DISC_STORED, .length = state->info.logical_size - offset};
    return xd_disc_result(XD_DISC_OK);
}

XdDiscResult xd_disc_read_exact(XdDisc *disc, uint64_t offset, uint64_t length,
                                 void *dest, size_t capacity)
{
    XdDiscResult result = xd_disc_check(disc, false);
    if (result.code != XD_DISC_OK) {
        return result;
    }
    struct XdDiscState *state = disc->state;
    uint64_t logical_size = state->info.logical_size;
    if (length > UINT64_MAX - offset) {
        return xd_disc_result(XD_DISC_OVERFLOW);
    }
    if (offset > logical_size || length > logical_size - offset) {
        return xd_disc_result(XD_DISC_OUT_OF_RANGE);
    }
#if SIZE_MAX < UINT64_MAX
    if (length > SIZE_MAX) {
        return xd_disc_result(XD_DISC_OVERFLOW);
    }
#endif
    if (length > XD_DISC_WINDOW_MAX) {
        return xd_disc_result(XD_DISC_LIMIT_EXCEEDED);
    }
    if (length == 0) {
        return xd_disc_result(XD_DISC_OK);
    }
    if (dest == NULL || (size_t)length > capacity) {
        return xd_disc_result(XD_DISC_INVALID_ARGUMENT);
    }
    if (state->info.format == XD_DISC_ISO) {
        return xd_disc_from_source(xd_source_read_exact(&state->source, offset, length,
                                                         dest, capacity));
    }
    return xd_ciso_read(state, offset, (size_t)length, dest);
}
