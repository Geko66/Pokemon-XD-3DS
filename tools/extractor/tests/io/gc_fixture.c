/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
#include "gc_fixture.h"
#include "xd_test.h"

#include <string.h>

void fixture_be32(unsigned char *bytes, uint32_t value)
{
    bytes[0] = (unsigned char)(value >> 24);
    bytes[1] = (unsigned char)(value >> 16);
    bytes[2] = (unsigned char)(value >> 8);
    bytes[3] = (unsigned char)value;
}

void fixture_le32(unsigned char *bytes, uint32_t value)
{
    bytes[0] = (unsigned char)value;
    bytes[1] = (unsigned char)(value >> 8);
    bytes[2] = (unsigned char)(value >> 16);
    bytes[3] = (unsigned char)(value >> 24);
}

void fixture_entry(GcFixture *fixture, uint32_t index, uint8_t type,
                   uint32_t name_offset, uint32_t first, uint32_t second)
{
    CHECK(index < (sizeof(fixture->bytes) - FIX_FST) / 12u && name_offset <= UINT32_C(0xffffff));
    unsigned char *entry = fixture->bytes + FIX_FST + 12u * index;
    fixture_be32(entry, ((uint32_t)type << 24) | name_offset);
    fixture_be32(entry + 4, first);
    fixture_be32(entry + 8, second);
}

void fixture_names(GcFixture *fixture, uint32_t count, const void *names, size_t size)
{
    CHECK(count > 0 && count <= (sizeof(fixture->bytes) - FIX_FST) / 12u);
    uint32_t bytes = 12u * count;
    CHECK(size <= sizeof(fixture->bytes) - FIX_FST - bytes);
    fixture_entry(fixture, 0, 1, 0, 0, count);
    fixture_be32(fixture->bytes + 0x428, bytes + (uint32_t)size);
    fixture_be32(fixture->bytes + 0x42c, bytes + (uint32_t)size + 8u);
    if (size != 0) {
        memcpy(fixture->bytes + FIX_FST + bytes, names, size);
    }
}

void fixture_init(GcFixture *fixture, const char id[6], uint8_t revision, uint32_t region)
{
    memset(fixture, 0, sizeof(*fixture));
    memcpy(fixture->bytes, id, 6);
    fixture->bytes[7] = revision;
    memcpy(fixture->bytes + 0x20, "invented fixture", 16);
    fixture_be32(fixture->bytes + 0x1c, UINT32_C(0xc2339f3d));
    fixture_be32(fixture->bytes + 0x420, FIX_DOL);
    fixture_be32(fixture->bytes + 0x424, FIX_FST);
    fixture_be32(fixture->bytes + 0x458, region);
    fixture_be32(fixture->bytes + FIX_APP + 0x14, 16);
    fixture_be32(fixture->bytes + FIX_APP + 0x18, 8);
    fixture_be32(fixture->bytes + FIX_DOL, 0x100);
    fixture_be32(fixture->bytes + FIX_DOL + 0x90, 8);
    fixture_names(fixture, 1, NULL, 0);
}
