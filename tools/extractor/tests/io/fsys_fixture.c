/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
#include "fsys_fixture.h"

#include <string.h>

const uint32_t fs_descriptor[FS_MEMBERS] = {0x581, 0x510, 0x5ca, 0x611};

void fs_envelope(unsigned char *bytes, uint32_t size, uint32_t table,
                  uint32_t names, uint32_t data, uint32_t count)
{
    memset(bytes, 0, size);
    memcpy(bytes, "FSYS", 4);
    fixture_be32(bytes + 0x0c, count);
    fixture_be32(bytes + 0x20, size);
    fixture_be32(bytes + 0x40, table);
    fixture_be32(bytes + 0x44, names);
    fixture_be32(bytes + 0x48, data);
    memcpy(bytes + size - 4, "FSYS", 4);
}

void fs_member_extent(unsigned char *descriptor, uint32_t start,
                      uint32_t stored, uint32_t expanded)
{
    fixture_be32(descriptor + 0x04, start);
    fixture_be32(descriptor + 0x08, expanded);
    fixture_be32(descriptor + 0x14, stored);
}

void fs_fixture_init(FsysFixture *fixture)
{
    unsigned char *bytes = fixture->bytes;
    fs_envelope(bytes, FS_SIZE, FS_TABLE, FS_NAMES, FS_DATA, FS_MEMBERS);
    fixture_be32(bytes + 0x04, 0xe7d9a30bu);
    fixture_be32(bytes + 0x08, 0x12345678);
    fixture_be32(bytes + 0x1c, 0xf0f0f0f0u);
    bytes[0x5f] = 0xfc;
    const unsigned char unusual[] = {'.', '.', '/', '\\', 0xff, 0xc3, '(', 0};
    memcpy(bytes + FS_NAMES, unusual, sizeof(unusual));
    memcpy(bytes + 0x80, "NUL.txt", 8);
    for (uint32_t index = 0; index < FS_MEMBERS; ++index) {
        fixture_be32(bytes + FS_TABLE + 4 * index, fs_descriptor[index]);
        unsigned char *descriptor = bytes + fs_descriptor[index];
        fixture_be32(descriptor, 0x4231e7a5);
        fixture_be32(descriptor + 0x20, 0xd0000009u);
        descriptor[0x2f] = 0x5e;
        fs_member_extent(descriptor, FS_END - 7, 7, 7);
        fixture_be32(descriptor + 0x24, FS_NAMES);
    }
    unsigned char *lzss = bytes + fs_descriptor[0];
    fs_member_extent(lzss, FS_LZSS, 20, 41);
    fixture_be32(lzss + 0x0c, 0x80000007u);
    fixture_be32(lzss + 0x1c, 0x80);
    memcpy(bytes + FS_LZSS, "LZSS", 4);
    fixture_be32(bytes + FS_LZSS + 4, 41);
    fixture_be32(bytes + FS_LZSS + 8, 20);
    fixture_be32(bytes + FS_LZSS + 12, 0x89abcdefu);
    /* The compressed bytes are invented and intentionally not a stream. */
    memset(bytes + FS_LZSS + 16, 0xab, 4);
    unsigned char *empty = bytes + fs_descriptor[2];
    fs_member_extent(empty, FS_END, 0, 0);
    fixture_be32(empty + 0x24, 0x83 + 4); /* The terminator at the end of NUL.txt. */
    fixture_be32(bytes + fs_descriptor[3] + 0x24, 0);
    memcpy(bytes + FS_END - 7, "LZSS?!", 7);
}
