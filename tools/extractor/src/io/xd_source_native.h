/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
#ifndef XD_EXTRACTOR_SOURCE_NATIVE_H
#define XD_EXTRACTOR_SOURCE_NATIVE_H

#include "xd_source.h"

typedef struct XdNativeSource XdNativeSource;

typedef struct XdNativeRead {
    XdSourceResult result;
    size_t size;
    bool interrupted;
} XdNativeRead;

XdSourceResult xd_native_open(const XdSourcePath *path, XdSourceProfile profile,
                              XdNativeSource **out, XdSourceInfo *info);
void xd_native_close(XdNativeSource *native);
XdSourceResult xd_native_check(XdNativeSource *native, bool check_path);
XdNativeRead xd_native_read(XdNativeSource *native, uint64_t offset, void *dest, size_t length);

#endif
