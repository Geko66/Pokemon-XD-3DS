/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
#ifndef XD_TEST_GC_FIXTURE_H
#define XD_TEST_GC_FIXTURE_H

#include <stddef.h>
#include <stdint.h>

enum {
    FIX_BOOT_SIZE = 0x440,
    FIX_APP = 0x2440,
    FIX_DOL = 0x3000,
    FIX_FST = 0x5000,
    FIX_FILE = 0x10000,
    FIX_BLOCK = 0x200000,
    FIX_CISO_HEADER = 0x8000,
    FIX_CISO_LAST = 696
};

typedef struct GcFixture {
    unsigned char bytes[FIX_FILE];
} GcFixture;

void fixture_be32(unsigned char *bytes, uint32_t value);
void fixture_le32(unsigned char *bytes, uint32_t value);
void fixture_init(GcFixture *fixture, const char id[6], uint8_t revision, uint32_t region);
void fixture_entry(GcFixture *fixture, uint32_t index, uint8_t type,
                   uint32_t name_offset, uint32_t first, uint32_t second);
void fixture_names(GcFixture *fixture, uint32_t count, const void *names, size_t size);

#endif
