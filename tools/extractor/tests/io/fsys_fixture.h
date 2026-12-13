/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
#ifndef XD_TEST_FSYS_FIXTURE_H
#define XD_TEST_FSYS_FIXTURE_H

#include "gc_fixture.h"

enum {
    FS_SIZE = 0x820,
    FS_TABLE = 0x63,
    FS_NAMES = 0x75,
    FS_DATA = 0x659,
    FS_END = 0x800,
    FS_LZSS = 0x663,
    FS_MEMBERS = 4
};

typedef struct FsysFixture {
    unsigned char bytes[FS_SIZE];
} FsysFixture;

extern const uint32_t fs_descriptor[FS_MEMBERS];
void fs_fixture_init(FsysFixture *fixture);
void fs_envelope(unsigned char *bytes, uint32_t size, uint32_t table,
                  uint32_t names, uint32_t data, uint32_t count);
void fs_member_extent(unsigned char *descriptor, uint32_t start,
                      uint32_t stored, uint32_t expanded);

#endif
