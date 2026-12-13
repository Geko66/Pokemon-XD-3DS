/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
#include "fsys_fixture.h"
#include "xd_fsys.h"
#include "xd_source_native.h"
#include "xd_test.h"

#include <inttypes.h>
#include <string.h>

#ifdef _WIN32
static const XdSourcePath fake_path[] = L"C:\\synthetic-fsys.bin";
#else
static const XdSourcePath fake_path[] = "/synthetic-fsys.bin";
#endif

#define BASE UINT64_C(0x10000003b)
#define SOURCE_LENGTH (BASE + UINT64_C(0x100800000))

struct XdNativeSource {
    bool active;
};

typedef enum Fault {
    NO_FAULT,
    READ_IO,
    PARTIAL_EOF,
    PARTIAL_THEN_OK,
    CHANGE_DURING_READ
} Fault;

static struct XdNativeSource native;
static FsysFixture fixture;
static unsigned char *image = fixture.bytes;
static uint64_t image_size = sizeof(fixture.bytes);
static uint64_t requested_extent;
static uint64_t injection_at;
static Fault fault;
static bool changed;
static unsigned int closes;
static unsigned int injections;
static unsigned int data_reads;
static bool check_prefix_budget;

XdSourceResult xd_native_open(const XdSourcePath *path, XdSourceProfile profile,
                              XdNativeSource **out, XdSourceInfo *info)
{
    CHECK(path == fake_path && !native.active);
    native.active = true;
    *out = &native;
    *info = (XdSourceInfo){
        .size = SOURCE_LENGTH,
        .assurance = profile == XD_SOURCE_TRY_READ_LEASE
            ? XD_SOURCE_READ_LEASE_CANDIDATE : XD_SOURCE_UNVERIFIED
    };
    return XD_SOURCE_OK;
}

void xd_native_close(XdNativeSource *source)
{
    if (source == NULL) {
        return;
    }
    CHECK(source == &native && native.active);
    native.active = false;
    ++closes;
}

XdSourceResult xd_native_check(XdNativeSource *source, bool check_path)
{
    (void)check_path;
    CHECK(source == &native && native.active);
    return changed ? XD_SOURCE_CHANGED : XD_SOURCE_OK;
}

XdNativeRead xd_native_read(XdNativeSource *source, uint64_t offset, void *dest, size_t length)
{
    CHECK(source == &native && native.active);
    if (offset == 0) {
        CHECK(length == 4);
        memset(dest, 0, length);
        return (XdNativeRead){.size = length};
    }
    CHECK(offset >= BASE && offset - BASE <= requested_extent);
    uint64_t relative = offset - BASE;
    CHECK(length <= requested_extent - relative);
    CHECK(relative <= image_size && length <= image_size - relative);
    if (check_prefix_budget && relative >= FS_DATA && relative < FS_END) {
        CHECK((relative >= FS_LZSS && relative + length <= FS_LZSS + 16) ||
              (relative == FS_END - 7 && length == 4));
        ++data_reads;
    }
    if (fault != NO_FAULT && relative >= injection_at && relative < injection_at + 4) {
        ++injections;
        if (fault == READ_IO) {
            return (XdNativeRead){.result = XD_SOURCE_READ_IO};
        }
        if (fault == PARTIAL_EOF && relative == injection_at + 1) {
            return (XdNativeRead){.size = 0};
        }
        if ((fault == PARTIAL_EOF || fault == PARTIAL_THEN_OK) && relative == injection_at) {
            length = 1;
        }
        if (fault == CHANGE_DURING_READ) {
            changed = true;
        }
    }
    memcpy(dest, image + (size_t)relative, length);
    return (XdNativeRead){.size = length};
}

static void open_disc(XdDisc *disc, XdSourceProfile profile)
{
    changed = false;
    CHECK(xd_disc_open(disc, fake_path, profile, XD_DISC_ISO, XD_DISC_SIZE_UNSPECIFIED).code
          == XD_DISC_OK);
}

static XdFsysResult read_fsys(XdFsys *fsys, XdDisc *disc, uint64_t length,
                              const XdFsysLimits *limits)
{
    requested_extent = length;
    return xd_fsys_open(fsys, disc, BASE, length, limits);
}

static void expect(XdDisc *disc, uint64_t length, const XdFsysLimits *limits, XdFsysCode code)
{
    XdFsys fsys = XD_FSYS_INIT;
    XdFsysResult actual = read_fsys(&fsys, disc, length, limits);
    if (actual.code != code) {
        fprintf(stderr, "length %" PRIu64 " expected FSYS code %d, got %d\n",
                length, (int)code, (int)actual.code);
    }
    CHECK(actual.code == code);
    CHECK((fsys.state != NULL) == (code == XD_FSYS_OK));
    xd_fsys_close(&fsys);
}

static void expect_source(XdFsysResult actual, XdSourceResult code)
{
    CHECK(actual.code == XD_FSYS_DISC_ERROR && actual.disc_error.code == XD_DISC_SOURCE_ERROR &&
          actual.disc_error.source_error == code);
}

static unsigned char *descriptor(uint32_t index)
{
    return fixture.bytes + fs_descriptor[index];
}

static void verify_metadata(XdDisc *disc)
{
    XdFsys fsys;
    xd_fsys_init(&fsys);
    XdFsysInfo info = {.member_count = 122};
    CHECK(xd_fsys_info(&fsys, &info).code == XD_FSYS_BAD_STATE && info.member_count == 122);
    check_prefix_budget = true;
    data_reads = 0;
    CHECK(read_fsys(&fsys, disc, FS_SIZE, NULL).code == XD_FSYS_OK && data_reads == 4);
    check_prefix_budget = false;
    CHECK(read_fsys(&fsys, disc, FS_SIZE, NULL).code == XD_FSYS_BAD_STATE);
    CHECK(xd_fsys_info(&fsys, &info).code == XD_FSYS_OK);
    CHECK(info.disc_offset == BASE && info.declared_size == FS_SIZE && info.member_count == FS_MEMBERS);
    CHECK(info.table_offset == FS_TABLE && info.names_offset == FS_NAMES &&
          info.names_end == fs_descriptor[1] && info.data_offset == FS_DATA && info.data_end == FS_END);
    CHECK(info.positive_ends_at_footer == 2 && info.empty_at_footer == 1);
    CHECK(info.assurance == XD_SOURCE_UNVERIFIED);
    CHECK(memcmp(info.header, fixture.bytes, sizeof(info.header)) == 0);
    CHECK(memcmp(info.footer, fixture.bytes + FS_END, sizeof(info.footer)) == 0);
    const unsigned char unusual[] = {'.', '.', '/', '\\', 0xff, 0xc3, '('};
    for (uint32_t index = 0; index < FS_MEMBERS; ++index) {
        XdFsysMember member;
        CHECK(xd_fsys_member(&fsys, index, &member).code == XD_FSYS_OK);
        CHECK(member.index == index && member.descriptor_offset == fs_descriptor[index]);
        CHECK(member.id == 0x4231 && member.type == 0xe7 && member.residual == 0xa5);
        CHECK(member.type_index == 0xd0000009u);
        CHECK(memcmp(member.descriptor, descriptor(index), sizeof(member.descriptor)) == 0);
        CHECK(member.disc_offset == BASE + member.data_offset);
        CHECK(member.range_alias == (index == 1 || index == 3));
        CHECK(member.coverage == (index == 2 ? XD_FSYS_EMPTY : XD_FSYS_STORED));
        if (index < 2) {
            CHECK(member.name.offset == FS_NAMES && member.name.length == sizeof(unusual) &&
                  memcmp(member.name.bytes, unusual, sizeof(unusual)) == 0);
        } else {
            CHECK(member.name.length == 0 && (member.name.bytes != NULL) == (index == 2));
        }
        if (index == 0) {
            CHECK(member.compression == XD_FSYS_LZSS && member.flags == 0x80000007u);
            CHECK(member.stored_size == 20 && member.expanded_size == 41);
            CHECK(member.lzss_reserved == 0x89abcdefu && member.has_lzss_magic);
            CHECK(member.alternate_name.length == 7 &&
                  memcmp(member.alternate_name.bytes, "NUL.txt", 7) == 0);
        } else {
            CHECK(member.compression == XD_FSYS_UNCOMPRESSED && member.alternate_name.bytes == NULL);
            CHECK(member.prefix_sampled == (index != 2) && member.has_lzss_magic == (index != 2));
        }
    }
    XdFsysMember untouched = {.index = 111};
    CHECK(xd_fsys_member(&fsys, FS_MEMBERS, &untouched).code == XD_FSYS_OUT_OF_RANGE &&
          untouched.index == 111);
    CHECK(xd_fsys_info(&fsys, NULL).code == XD_FSYS_INVALID_ARGUMENT);
    CHECK(xd_fsys_member(&fsys, 0, NULL).code == XD_FSYS_INVALID_ARGUMENT);
    expect_source(xd_fsys_check(&fsys, true), XD_SOURCE_UNSTABLE);
    CHECK(xd_fsys_check(&fsys, false).code == XD_FSYS_OK);
    xd_fsys_close(&fsys);
    xd_fsys_close(&fsys);
    xd_fsys_close(NULL);
    CHECK(native.active);
}

static void verify_structures(void)
{
    static const struct {
        uint32_t offset;
        uint32_t value;
        XdFsysCode code;
    } edits[] = {
        {0, 0, XD_FSYS_UNRECOGNIZED},
        {0x20, UINT32_MAX, XD_FSYS_TRUNCATED},
        {0x20, FS_SIZE - 1, XD_FSYS_MALFORMED},
        {0x0c, UINT32_MAX, XD_FSYS_LIMIT_EXCEEDED},
        {0x0c, 5, XD_FSYS_MALFORMED},
        {0x40, 0x5f, XD_FSYS_MALFORMED},
        {0x40, UINT32_MAX, XD_FSYS_MALFORMED},
        {0x44, FS_DATA + 1, XD_FSYS_MALFORMED},
        {0x48, FS_END + 1, XD_FSYS_MALFORMED},
        {FS_TABLE, 0x510, XD_FSYS_MALFORMED},
        {FS_TABLE, 0x511, XD_FSYS_MALFORMED},
        {FS_TABLE, FS_DATA - 0x2f, XD_FSYS_MALFORMED},
        {FS_TABLE, FS_NAMES - 1, XD_FSYS_MALFORMED},
        {FS_TABLE, UINT32_MAX, XD_FSYS_MALFORMED},
        {0x581 + 0x04, FS_DATA - 1, XD_FSYS_OUT_OF_RANGE},
        {0x581 + 0x04, FS_END - 19, XD_FSYS_OUT_OF_RANGE},
        {0x581 + 0x04, FS_END, XD_FSYS_OUT_OF_RANGE},
        {0x581 + 0x04, UINT32_MAX, XD_FSYS_OUT_OF_RANGE},
        {0x581 + 0x14, UINT32_MAX, XD_FSYS_OUT_OF_RANGE},
        {0x5ca + 0x04, FS_END + 1, XD_FSYS_OUT_OF_RANGE},
        {0x581 + 0x1c, 0x510, XD_FSYS_MALFORMED},
        {0x581 + 0x24, FS_NAMES - 1, XD_FSYS_MALFORMED},
        {0x510 + 0x04, FS_END - 8, XD_FSYS_MALFORMED},
        {0x510 + 0x14, 6, XD_FSYS_MALFORMED},
        {0x581 + 0x14, 3, XD_FSYS_COMPRESSION_INCONSISTENT},
        {0x581 + 0x14, 15, XD_FSYS_COMPRESSION_INCONSISTENT},
        {0x581 + 0x0c, 0, XD_FSYS_COMPRESSION_INCONSISTENT},
        {FS_LZSS + 4, 42, XD_FSYS_COMPRESSION_INCONSISTENT},
        {FS_LZSS + 8, 24, XD_FSYS_COMPRESSION_INCONSISTENT},
        {FS_SIZE - 4, 0, XD_FSYS_MALFORMED},
        {FS_END + 24, 1, XD_FSYS_UNSUPPORTED_FOOTER}
    };
    XdDisc disc = XD_DISC_INIT;
    open_disc(&disc, XD_SOURCE_DIAGNOSTIC);
    fs_fixture_init(&fixture);
    verify_metadata(&disc);
    for (uint32_t length = 0; length < FS_SIZE; ++length) {
        expect(&disc, length, NULL, XD_FSYS_TRUNCATED);
    }
    expect(&disc, UINT64_C(0x100000000), NULL, XD_FSYS_OUT_OF_RANGE);
    XdFsys fsys = XD_FSYS_INIT;
    CHECK(xd_fsys_open(&fsys, &disc, UINT64_MAX - 2, 4, NULL).code == XD_FSYS_OVERFLOW);
    CHECK(xd_fsys_open(&fsys, &disc, SOURCE_LENGTH, 1, NULL).code == XD_FSYS_OUT_OF_RANGE);
    CHECK(xd_fsys_open(&fsys, NULL, BASE, FS_SIZE, NULL).code == XD_FSYS_INVALID_ARGUMENT);
    CHECK(xd_fsys_check(NULL, false).code == XD_FSYS_INVALID_ARGUMENT);
    for (size_t index = 0; index < sizeof(edits) / sizeof(*edits); ++index) {
        fs_fixture_init(&fixture);
        fixture_be32(fixture.bytes + edits[index].offset, edits[index].value);
        expect(&disc, FS_SIZE, NULL, edits[index].code);
    }
    fs_envelope(fixture.bytes, 0x80, 0x60, 0x60, 0x60, 0);
    expect(&disc, 0x80, NULL, XD_FSYS_OK);
    fs_fixture_init(&fixture);
    XdFsysLimits limits = XD_FSYS_LIMITS_DEFAULT;
    limits.max_members = FS_MEMBERS - 1;
    expect(&disc, FS_SIZE, &limits, XD_FSYS_LIMIT_EXCEEDED);
    limits.max_members = XD_FSYS_MAX_MEMBERS + 1;
    expect(&disc, FS_SIZE, &limits, XD_FSYS_INVALID_ARGUMENT);
    limits.max_members = FS_MEMBERS;
    limits.max_names_bytes = 0x510 - FS_NAMES - 1;
    expect(&disc, FS_SIZE, &limits, XD_FSYS_LIMIT_EXCEEDED);
    ++limits.max_names_bytes;
    limits.max_name_scan = 7;
    expect(&disc, FS_SIZE, &limits, XD_FSYS_LIMIT_EXCEEDED);
    ++limits.max_name_scan;
    expect(&disc, FS_SIZE, &limits, XD_FSYS_OK);
    memset(fixture.bytes + 0x90, 'q', 1024);
    fixture_be32(descriptor(0) + 0x24, 0x90);
    expect(&disc, FS_SIZE, NULL, XD_FSYS_LIMIT_EXCEEDED);
    fixture.bytes[0x90 + 1023] = 0;
    expect(&disc, FS_SIZE, NULL, XD_FSYS_OK);
    fixture_be32(descriptor(0) + 0x24, 0x50f);
    fixture.bytes[0x50f] = 'q';
    expect(&disc, FS_SIZE, NULL, XD_FSYS_MALFORMED);
    fs_fixture_init(&fixture);
    memcpy(fixture.bytes + FS_LZSS, "OPA!", 4);
    CHECK(read_fsys(&fsys, &disc, FS_SIZE, NULL).code == XD_FSYS_OK);
    XdFsysMember opaque;
    CHECK(xd_fsys_member(&fsys, 0, &opaque).code == XD_FSYS_OK);
    CHECK(opaque.compression == XD_FSYS_UNKNOWN_COMPRESSION && opaque.prefix_sampled &&
          !opaque.has_lzss_magic);
    xd_fsys_close(&fsys);
    fs_fixture_init(&fixture);
    fs_member_extent(descriptor(0), FS_LZSS, 16, 0);
    fixture_be32(fixture.bytes + FS_LZSS + 4, 0);
    fixture_be32(fixture.bytes + FS_LZSS + 8, 16);
    expect(&disc, FS_SIZE, NULL, XD_FSYS_OK);
    xd_disc_close(&disc);
    printf("%u truncation offsets, %zu malformed/policy mutations\n",
           (unsigned int)FS_SIZE, sizeof(edits) / sizeof(*edits));
}

static void verify_faults(void)
{
    static const uint32_t stages[] = {0, FS_END, FS_TABLE, FS_NAMES, 0x581, FS_LZSS, FS_LZSS + 4};
    fs_fixture_init(&fixture);
    for (size_t index = 0; index < sizeof(stages) / sizeof(*stages); ++index) {
        XdDisc disc = XD_DISC_INIT;
        XdFsys fsys = XD_FSYS_INIT;
        open_disc(&disc, XD_SOURCE_DIAGNOSTIC);
        injection_at = stages[index];
        injections = 0;
        fault = READ_IO;
        expect_source(read_fsys(&fsys, &disc, FS_SIZE, NULL), XD_SOURCE_READ_IO);
        CHECK(fsys.state == NULL && injections == 1 && native.active);
        fault = PARTIAL_EOF;
        injections = 0;
        expect_source(read_fsys(&fsys, &disc, FS_SIZE, NULL), XD_SOURCE_TRUNCATED);
        CHECK(fsys.state == NULL && injections == 2 && native.active);
        fault = PARTIAL_THEN_OK;
        injections = 0;
        CHECK(read_fsys(&fsys, &disc, FS_SIZE, NULL).code == XD_FSYS_OK && injections == 2);
        xd_fsys_close(&fsys);
        fault = CHANGE_DURING_READ;
        unsigned int before = closes;
        expect_source(read_fsys(&fsys, &disc, FS_SIZE, NULL), XD_SOURCE_CHANGED);
        CHECK(fsys.state == NULL && closes == before + 1 && !native.active);
        changed = false;
        expect_source(read_fsys(&fsys, &disc, FS_SIZE, NULL), XD_SOURCE_CHANGED);
        xd_disc_close(&disc);
    }
    XdDisc disc = XD_DISC_INIT;
    XdFsys fsys = XD_FSYS_INIT;
    fault = NO_FAULT;
    open_disc(&disc, XD_SOURCE_TRY_READ_LEASE);
    CHECK(read_fsys(&fsys, &disc, FS_SIZE, NULL).code == XD_FSYS_OK);
    XdFsysInfo info;
    CHECK(xd_fsys_info(&fsys, &info).code == XD_FSYS_OK &&
          info.assurance == XD_SOURCE_READ_LEASE_CANDIDATE);
    expect_source(xd_fsys_check(&fsys, true), XD_SOURCE_UNSTABLE);
    XdFsysMember cached;
    CHECK(xd_fsys_member(&fsys, 0, &cached).code == XD_FSYS_OK);
    changed = true;
    XdFsysMember untouched = {.index = 33};
    expect_source(xd_fsys_member(&fsys, 99, &untouched), XD_SOURCE_CHANGED);
    CHECK(untouched.index == 33);
    XdFsysInfo untouched_info = {.member_count = 191};
    expect_source(xd_fsys_info(&fsys, &untouched_info), XD_SOURCE_CHANGED);
    CHECK(untouched_info.member_count == 191);
    CHECK(cached.name.length == 7 && cached.name.bytes[4] == 0xff);
    changed = false;
    expect_source(xd_fsys_check(&fsys, false), XD_SOURCE_CHANGED);
    xd_fsys_close(&fsys);
    xd_disc_close(&disc);
    puts("28 fault scenarios across seven metadata stages, plus cached-view invalidation");
}

static void verify_window_budget(void)
{
    uint32_t desc = XD_DISC_WINDOW_MAX + 0x90u;
    uint32_t size = desc + 0x50;
    image = malloc(size);
    CHECK(image != NULL);
    image_size = size;
    fs_envelope(image, size, 0x60, 0x64, desc + 0x30, 1);
    fixture_be32(image + 0x60, desc);
    fs_member_extent(image + desc, desc + 0x30, 0, 0);
    fixture_be32(image + desc + 0x24, desc - 2);
    image[desc - 2] = 'z';
    XdDisc disc = XD_DISC_INIT;
    XdFsys fsys = XD_FSYS_INIT;
    open_disc(&disc, XD_SOURCE_DIAGNOSTIC);
    CHECK(read_fsys(&fsys, &disc, size, NULL).code == XD_FSYS_OK);
    XdFsysMember member;
    CHECK(xd_fsys_member(&fsys, 0, &member).code == XD_FSYS_OK &&
          member.name.length == 1 && member.name.bytes[0] == 'z');
    xd_fsys_close(&fsys);
    injection_at = 0x64 + XD_DISC_WINDOW_MAX;
    injections = 0;
    fault = READ_IO;
    expect_source(read_fsys(&fsys, &disc, size, NULL), XD_SOURCE_READ_IO);
    CHECK(fsys.state == NULL && injections == 1);
    fault = NO_FAULT;
    xd_disc_close(&disc);
    free(image);
    image = fixture.bytes;
    image_size = sizeof(fixture.bytes);
}

static uint32_t random_value(uint32_t *state)
{
    *state ^= *state << 13;
    *state ^= *state >> 17;
    *state ^= *state << 5;
    return *state;
}

static void verify_generated(void)
{
    enum { CASES = 4096, CELLS = 32, DATA = FS_END - CELLS };
    uint32_t seed = UINT32_C(0x93f1c52b);
    unsigned int accepted = 0, partial = 0, outside = 0, aliases = 0;
    XdDisc disc = XD_DISC_INIT;
    open_disc(&disc, XD_SOURCE_DIAGNOSTIC);
    for (unsigned int trial = 0; trial < CASES; ++trial) {
        XdFsys fsys = XD_FSYS_INIT;
        fs_fixture_init(&fixture);
        unsigned int occupants[CELLS] = {0};
        unsigned int masks[FS_MEMBERS] = {0};
        uint32_t starts[FS_MEMBERS];
        uint32_t sizes[FS_MEMBERS];
        uint32_t slots[FS_MEMBERS] = {0, 1, 2, 3};
        for (uint32_t i = FS_MEMBERS - 1; i > 0; --i) {
            uint32_t j = random_value(&seed) % (i + 1);
            uint32_t old = slots[i];
            slots[i] = slots[j];
            slots[j] = old;
        }
        bool bad_range = false;
        bool bad_overlap = false;
        bool sharing[FS_MEMBERS] = {false};
        for (uint32_t index = 0; index < FS_MEMBERS; ++index) {
            starts[index] = random_value(&seed) % (CELLS + 1);
            sizes[index] = random_value(&seed) % 9;
            if (index != 0 && trial % 7 == 0) {
                starts[index] = starts[index - 1];
                sizes[index] = sizes[index - 1];
            }
            if ((trial + index) % 11 == 0) {
                sizes[index] = 0;
            }
            fixture_be32(fixture.bytes + FS_TABLE + 4 * index, fs_descriptor[slots[index]]);
            unsigned char *bytes = descriptor(slots[index]);
            fixture_be32(bytes + 0x0c, 0);
            fs_member_extent(bytes, DATA + starts[index], sizes[index], sizes[index]);
            /* Independent oracle enumerates each occupied byte and compares
             * ownership bitmaps. It never sorts or intersects endpoints. */
            for (uint32_t byte = 0; byte < sizes[index]; ++byte) {
                uint32_t cell = starts[index] + byte;
                if (cell >= CELLS) {
                    bad_range = true;
                } else {
                    masks[index] |= UINT32_C(1) << cell;
                    occupants[cell] |= 1u << index;
                }
            }
        }
        for (size_t cell = 0; cell < CELLS; ++cell) {
            for (unsigned int i = 0; i < FS_MEMBERS; ++i) {
                for (unsigned int j = i + 1; j < FS_MEMBERS; ++j) {
                    unsigned int pair = (1u << i) | (1u << j);
                    if ((occupants[cell] & pair) == pair) {
                        if (masks[i] == masks[j]) {
                            sharing[i] = sharing[j] = true;
                        } else {
                            bad_overlap = true;
                        }
                    }
                }
            }
        }
        XdFsysCode expected = bad_range ? XD_FSYS_OUT_OF_RANGE :
            (bad_overlap ? XD_FSYS_MALFORMED : XD_FSYS_OK);
        XdFsysCode actual = read_fsys(&fsys, &disc, FS_SIZE, NULL).code;
        if (actual != expected) {
            fprintf(stderr, "seed 0x93f1c52b trial %u expected %d got %d\n",
                    trial, (int)expected, (int)actual);
        }
        CHECK(expected == actual);
        if (expected == XD_FSYS_OK) {
            ++accepted;
            XdFsysInfo info;
            CHECK(xd_fsys_info(&fsys, &info).code == XD_FSYS_OK && info.member_count == FS_MEMBERS);
            unsigned int ends = 0, empty_ends = 0;
            for (uint32_t index = 0; index < FS_MEMBERS; ++index) {
                XdFsysMember member;
                CHECK(xd_fsys_member(&fsys, index, &member).code == XD_FSYS_OK);
                CHECK(member.index == index && member.descriptor_offset == fs_descriptor[slots[index]]);
                CHECK(member.data_offset == DATA + starts[index] && member.stored_size == sizes[index]);
                CHECK(member.range_alias == sharing[index]);
                CHECK(member.coverage == (sizes[index] != 0 ? XD_FSYS_STORED : XD_FSYS_EMPTY));
                aliases += (unsigned int)sharing[index];
                if (starts[index] + sizes[index] == CELLS) {
                    ends += sizes[index] != 0;
                    empty_ends += sizes[index] == 0;
                }
            }
            CHECK(info.positive_ends_at_footer == ends && info.empty_at_footer == empty_ends);
        } else {
            CHECK(fsys.state == NULL);
            partial += (unsigned int)(!bad_range && bad_overlap);
            outside += (unsigned int)bad_range;
        }
        xd_fsys_close(&fsys);
    }
    CHECK(accepted != 0 && partial != 0 && outside != 0 && aliases != 0);
    xd_disc_close(&disc);
    printf("seed 0x93f1c52b: %u trials, %u accepted, %u partial, %u outside, %u alias entries\n",
           (unsigned int)CASES, accepted, partial, outside, aliases);
}

int main(int argc, char **argv)
{
    CHECK(argc == 2);
    if (strcmp(argv[1], "structure") == 0) {
        verify_structures();
        verify_window_budget();
    } else if (strcmp(argv[1], "faults") == 0) {
        verify_faults();
    } else {
        CHECK(strcmp(argv[1], "generated") == 0);
        verify_generated();
    }
    return EXIT_SUCCESS;
}
