/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
#include "xd_source.h"
#include "xd_source_native.h"

#include <stdlib.h>
#include <string.h>

struct XdSourceState {
    XdNativeSource *native;
    XdSourceInfo info;
    XdSourceResult invalid_reason;
};

enum { MAX_INTERRUPTS = 16 };

void xd_source_init(XdFileSource *source)
{
    if (source != NULL) {
        source->state = NULL;
    }
}

XdSourceResult xd_source_open(XdFileSource *source, const XdSourcePath *path,
                              XdSourceProfile profile)
{
    if (source == NULL || path == NULL || path[0] == 0 ||
        (profile != XD_SOURCE_DIAGNOSTIC && profile != XD_SOURCE_REQUIRE_STABLE &&
         profile != XD_SOURCE_TRY_READ_LEASE)) {
        return XD_SOURCE_INVALID_ARGUMENT;
    }
    if (source->state != NULL) {
        return XD_SOURCE_BAD_STATE;
    }

    struct XdSourceState *state = calloc(1, sizeof(*state));
    if (state == NULL) {
        return XD_SOURCE_OUT_OF_MEMORY;
    }
    XdSourceResult result = xd_native_open(path, profile, &state->native, &state->info);
    if (result != XD_SOURCE_OK) {
        free(state);
        return result;
    }
    source->state = state;
    return XD_SOURCE_OK;
}

void xd_source_close(XdFileSource *source)
{
    if (source != NULL && source->state != NULL) {
        xd_native_close(source->state->native);
        free(source->state);
        source->state = NULL;
    }
}

static XdSourceResult session_result(const XdFileSource *source)
{
    if (source == NULL) {
        return XD_SOURCE_INVALID_ARGUMENT;
    }
    if (source->state == NULL) {
        return XD_SOURCE_BAD_STATE;
    }
    return source->state->invalid_reason;
}

static XdSourceResult invalidate_if_unstable(struct XdSourceState *state, XdSourceResult result)
{
    if (result == XD_SOURCE_CHANGED || result == XD_SOURCE_UNSTABLE) {
        state->invalid_reason = result;
        xd_native_close(state->native);
        state->native = NULL;
    }
    return result;
}

static XdSourceResult revalidate(struct XdSourceState *state, bool check_path)
{
    return invalidate_if_unstable(state, xd_native_check(state->native, check_path));
}

XdSourceResult xd_source_info(const XdFileSource *source, XdSourceInfo *out)
{
    XdSourceResult result = session_result(source);
    if (result != XD_SOURCE_OK) {
        return result;
    }
    if (out == NULL) {
        return XD_SOURCE_INVALID_ARGUMENT;
    }
    struct XdSourceState *state = source->state;
    result = revalidate(state, true);
    if (result == XD_SOURCE_OK) {
        *out = state->info;
    }
    return result;
}

XdSourceResult xd_source_check(XdFileSource *source, bool require_stable)
{
    XdSourceResult result = session_result(source);
    if (result != XD_SOURCE_OK) {
        return result;
    }
    struct XdSourceState *state = source->state;
    result = revalidate(state, true);
    if (result == XD_SOURCE_OK && require_stable &&
        state->info.assurance != XD_SOURCE_WINDOWS_SHARED_READ_ONLY) {
        return XD_SOURCE_UNSTABLE;
    }
    return result;
}

static XdSourceResult validate_read(const XdFileSource *source, uint64_t offset, uint64_t length,
                                    const void *dest, size_t capacity)
{
    XdSourceResult result = session_result(source);
    if (result != XD_SOURCE_OK) {
        return result;
    }
    uint64_t size = source->state->info.size;
    if (length > UINT64_MAX - offset) {
        return XD_SOURCE_OVERFLOW;
    }
    if (offset > size || length > size - offset) {
        return XD_SOURCE_OUT_OF_RANGE;
    }
#if SIZE_MAX < UINT64_MAX
    if (length > SIZE_MAX) {
        return XD_SOURCE_OVERFLOW;
    }
#endif
    if (length > XD_SOURCE_WINDOW_MAX) {
        return XD_SOURCE_LIMIT_EXCEEDED;
    }
    if (length != 0 && (dest == NULL || (size_t)length > capacity)) {
        return XD_SOURCE_INVALID_ARGUMENT;
    }
    return XD_SOURCE_OK;
}

static XdSourceResult transfer(struct XdSourceState *state, uint64_t offset, void *dest,
                               size_t length, size_t *transferred)
{
    for (unsigned int attempt = 0; attempt <= MAX_INTERRUPTS; ++attempt) {
        XdSourceResult check = revalidate(state, false);
        if (check != XD_SOURCE_OK) {
            return check;
        }
        XdNativeRead read = xd_native_read(state->native, offset, dest, length);
        check = revalidate(state, false);
        if (check != XD_SOURCE_OK) {
            return check;
        }
        if (read.interrupted) {
            continue;
        }
        if (read.result != XD_SOURCE_OK) {
            return invalidate_if_unstable(state, read.result);
        }
        if (read.size == 0) {
            return XD_SOURCE_TRUNCATED;
        }
        if (read.size > length) {
            return XD_SOURCE_READ_IO;
        }
        *transferred = read.size;
        return XD_SOURCE_OK;
    }
    return XD_SOURCE_READ_IO;
}

static XdSourceResult finish_window(struct XdSourceState *state, XdSourceResult result)
{
    if (state->invalid_reason != XD_SOURCE_OK) {
        return result;
    }
    XdSourceResult check = revalidate(state, true);
    return check == XD_SOURCE_OK ? result : check;
}

XdSourceResult xd_source_read_some(XdFileSource *source, uint64_t offset,
                                   uint64_t length, void *dest, size_t capacity,
                                   size_t *transferred)
{
    if (transferred == NULL) {
        return XD_SOURCE_INVALID_ARGUMENT;
    }
    XdSourceResult result = validate_read(source, offset, length, dest, capacity);
    if (result != XD_SOURCE_OK) {
        return result;
    }
    if (length == 0) {
        *transferred = 0;
        return XD_SOURCE_OK;
    }
    struct XdSourceState *state = source->state;
    result = revalidate(state, true);
    if (result != XD_SOURCE_OK) {
        return result;
    }
    size_t size = 0;
    result = finish_window(state, transfer(state, offset, dest, (size_t)length, &size));
    if (result == XD_SOURCE_OK) {
        *transferred = size;
    }
    return result;
}

XdSourceResult xd_source_read_exact(XdFileSource *source, uint64_t offset,
                                    uint64_t length, void *dest, size_t capacity)
{
    XdSourceResult result = validate_read(source, offset, length, dest, capacity);
    if (result != XD_SOURCE_OK || length == 0) {
        return result;
    }
    struct XdSourceState *state = source->state;
    result = revalidate(state, true);
    if (result != XD_SOURCE_OK) {
        return result;
    }
    size_t total = (size_t)length;
    unsigned char *window = malloc(total);
    if (window == NULL) {
        return XD_SOURCE_OUT_OF_MEMORY;
    }

    for (size_t done = 0; done < total;) {
        size_t count = 0;
        result = transfer(state, offset + (uint64_t)done, window + done, total - done, &count);
        if (result != XD_SOURCE_OK) {
            break;
        }
        done += count;
    }
    result = finish_window(state, result);
    if (result == XD_SOURCE_OK) {
        memcpy(dest, window, total);
    }
    free(window);
    return result;
}
