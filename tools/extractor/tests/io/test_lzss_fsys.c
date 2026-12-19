/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
#include "fsys_fixture.h"
#include "xd_lzss_fsys.h"
#include "xd_source_native.h"
#include "xd_test.h"

#include <string.h>

enum {
    ARCHIVE_SIZE = 0x1400,
    DESCRIPTOR = 0xc0,
    MEMBER_START = 0x1ac,
    PLAIN_START = 0x1380,
    TOKENS = 3640,
    STORED = 16 + TOKENS / 8 + TOKENS + 2,
    EXPANDED = TOKENS + 4,
    BLOCK_SIZE = 64,
    LOGICAL_BASE = 37,
    BLOCK_COUNT = (LOGICAL_BASE + ARCHIVE_SIZE + BLOCK_SIZE - 1) / BLOCK_SIZE,
    WINDOW_ARCHIVE_SIZE = 0x4000,
    READ_WINDOW = 4096,
    WINDOW_TOKENS = 11000,
    WINDOW_STORED = 16 + WINDOW_TOKENS / 8 + WINDOW_TOKENS + 2,
    WINDOW_EXPANDED = WINDOW_TOKENS + 2 + 17,
    CROSSING_TOKEN = 3639,
    CROSSING_OUTPUT = CROSSING_TOKEN + 2
};

#define HIGH_BASE UINT64_C(0x10000003b)
#define OPAQUE UINT32_C(0x49200435)

#ifdef _WIN32
static const XdSourcePath path[] = L"C:/lzss-synthetic.bin";
#else
static const XdSourcePath path[] = "/lzss-synthetic.bin";
#endif

struct XdNativeSource {
    bool open;
};

typedef enum Fault {
    NO_FAULT,
    READ_ERROR,
    SHORT_EOF,
    CHANGE_DURING_READ
} Fault;

typedef struct ReadSpan {
    uint64_t offset;
    size_t size;
} ReadSpan;

typedef struct FixtureSource {
    struct XdNativeSource handle;
    unsigned char archive[WINDOW_ARCHIVE_SIZE];
    unsigned char ciso[FIX_CISO_HEADER + BLOCK_COUNT * BLOCK_SIZE];
    uint64_t base;
    uint64_t size;
    uint32_t archive_size;
    uint32_t member_size;
    uint32_t fault_at;
    bool is_ciso;
    bool changed;
    bool meter_reads;
    bool capture_windows;
    Fault fault;
    unsigned int member_reads;
    unsigned int injected_reads;
    ReadSpan windows[5];
} FixtureSource;

static FixtureSource fixture;
static const XdLzssLimits limits = XD_LZSS_LIMITS_DEFAULT;

XdSourceResult xd_native_open(const XdSourcePath *name, XdSourceProfile profile,
                              XdNativeSource **out, XdSourceInfo *info)
{
    CHECK(name == path && !fixture.handle.open);
    fixture.handle.open = true;
    *out = &fixture.handle;
    *info = (XdSourceInfo){
        .size = fixture.size,
        .assurance = profile == XD_SOURCE_TRY_READ_LEASE ? XD_SOURCE_READ_LEASE_CANDIDATE :
                     profile == XD_SOURCE_REQUIRE_STABLE ? XD_SOURCE_WINDOWS_SHARED_READ_ONLY :
                     XD_SOURCE_UNVERIFIED
    };
    return XD_SOURCE_OK;
}

void xd_native_close(XdNativeSource *source)
{
    if (source != NULL) {
        CHECK(source == &fixture.handle && source->open);
        source->open = false;
    }
}

XdSourceResult xd_native_check(XdNativeSource *source, bool check_path)
{
    (void)check_path;
    CHECK(source == &fixture.handle && source->open);
    return fixture.changed ? XD_SOURCE_CHANGED : XD_SOURCE_OK;
}

XdNativeRead xd_native_read(XdNativeSource *source, uint64_t offset, void *dest, size_t count)
{
    CHECK(source == &fixture.handle && source->open);
    CHECK(offset <= fixture.size && count <= fixture.size - offset);
    if (fixture.is_ciso) {
        if (fixture.meter_reads) {
            uint64_t first = FIX_CISO_HEADER + LOGICAL_BASE + MEMBER_START;
            CHECK(offset >= first && offset + count <= first + fixture.member_size);
            ++fixture.member_reads;
        }
        memcpy(dest, fixture.ciso + (size_t)offset, count);
        return (XdNativeRead){.size = count};
    }
    if (offset == 0) {
        CHECK(count == 4 && !fixture.meter_reads);
        memset(dest, 0, count);
        return (XdNativeRead){.size = count};
    }
    CHECK(offset >= fixture.base);
    uint64_t relative = offset - fixture.base;
    if (fixture.meter_reads) {
        CHECK(relative >= MEMBER_START && relative + count <= MEMBER_START + fixture.member_size);
        if (fixture.capture_windows) {
            CHECK(fixture.member_reads < sizeof fixture.windows / sizeof fixture.windows[0]);
            fixture.windows[fixture.member_reads] = (ReadSpan){relative - MEMBER_START, count};
        }
        ++fixture.member_reads;
    }
    if (fixture.fault != NO_FAULT && relative >= fixture.fault_at) {
        ++fixture.injected_reads;
        if (fixture.fault == READ_ERROR) {
            return (XdNativeRead){.result = XD_SOURCE_READ_IO};
        }
        if (fixture.fault == SHORT_EOF) {
            if (fixture.injected_reads > 1) {
                return (XdNativeRead){.size = 0};
            }
            count = 1;
        } else {
            fixture.changed = true;
        }
    }
    memcpy(dest, fixture.archive + (size_t)relative, count);
    return (XdNativeRead){.size = count};
}

static unsigned char *make_member_archive(uint32_t archive_size, uint32_t stored,
                                          uint32_t expanded, uint32_t members)
{
    memset(&fixture, 0, sizeof fixture);
    fixture.base = HIGH_BASE;
    fixture.size = HIGH_BASE + archive_size;
    fixture.archive_size = archive_size;
    fixture.member_size = stored;
    fixture.fault_at = MEMBER_START + 16;
    unsigned char *archive = fixture.archive;
    CHECK(archive_size <= sizeof fixture.archive && MEMBER_START + stored < archive_size);
    fs_envelope(archive, archive_size, 0x60, 0x70, MEMBER_START, members);
    fixture_be32(archive + 0x60, DESCRIPTOR);
    fs_member_extent(archive + DESCRIPTOR, MEMBER_START, stored, expanded);
    fixture_be32(archive + DESCRIPTOR + 0x0c, UINT32_C(0x80000000));

    unsigned char *member = archive + MEMBER_START;
    memcpy(member, "LZSS", 4);
    fixture_be32(member + 4, expanded);
    fixture_be32(member + 8, stored);
    fixture_be32(member + 12, OPAQUE);
    return member;
}

static void make_archive(void)
{
    unsigned char *member = make_member_archive(ARCHIVE_SIZE, STORED, EXPANDED, 2);
    unsigned char *archive = fixture.archive;
    fixture_be32(archive + 0x64, DESCRIPTOR + 0x40);
    fs_member_extent(archive + DESCRIPTOR + 0x40, PLAIN_START, 4, 4);
    memcpy(archive + PLAIN_START, "LZSS", 4);
    unsigned int expanded = 0;
    unsigned int stored = 16;
    for (unsigned int i = 0; i < TOKENS; ++i) {
        if (i % 8u == 0) {
            member[stored++] = i == 0 ? 0xfdu : i == TOKENS - 8u ? 0x7fu : 0xffu;
        }
        if (i == 1 || i == TOKENS - 1u) {
            unsigned int position = (4077u + expanded) % 4096u;
            member[stored++] = (unsigned char)position;
            member[stored++] = (unsigned char)(position / 256u * 16u);
            expanded += 3;
        } else {
            member[stored++] = 'x';
            ++expanded;
        }
    }
    CHECK(stored == STORED && expanded == EXPANDED);
}

static unsigned char position_byte(size_t position)
{
    return (unsigned char)((position * 29u + position / 11u + position / 251u) % 256u);
}

static void make_window_archive(void)
{
    unsigned char *member = make_member_archive(WINDOW_ARCHIVE_SIZE, WINDOW_STORED,
                                               WINDOW_EXPANDED, 1);
    fixture.capture_windows = true;
    unsigned int stored = 16;
    unsigned int expanded = 0;
    for (unsigned int i = 0; i < WINDOW_TOKENS; ++i) {
        if (i % 8u == 0) {
            unsigned char control = 0xff;
            if (i == 0) {
                control = 0xfd;
            } else if (i == CROSSING_TOKEN - 7u) {
                control = 0x7f;
            }
            member[stored++] = control;
        }
        if (i == 1) {
            /* Repeat output byte 0 from position 0xfee. */
            member[stored++] = 0xee;
            member[stored++] = 0xf0;
            expanded += 3;
        } else if (i == CROSSING_TOKEN) {
            /* The last token of its group straddles the first payload window.
             * Position 0xe20 holds output byte 3634, seven bytes back.
             */
            CHECK(stored == 16 + READ_WINDOW - 1 && expanded == CROSSING_OUTPUT);
            member[stored++] = 0x20;
            member[stored++] = 0xef;
            expanded += 18;
        } else {
            member[stored++] = position_byte(expanded++);
        }
    }
    CHECK(stored == WINDOW_STORED && expanded == WINDOW_EXPANDED);
}

static void make_ciso(unsigned int omitted)
{
    fixture.is_ciso = true;
    fixture.base = LOGICAL_BASE;
    unsigned char blocks[BLOCK_COUNT * BLOCK_SIZE] = {0};
    CHECK(fixture.archive_size == ARCHIVE_SIZE);
    memcpy(blocks + LOGICAL_BASE, fixture.archive, fixture.archive_size);
    memcpy(fixture.ciso, "CISO", 4);
    fixture_le32(fixture.ciso + 4, BLOCK_SIZE);
    size_t written = FIX_CISO_HEADER;
    for (unsigned int block = 0; block < BLOCK_COUNT; ++block) {
        if (block != omitted) {
            fixture.ciso[8 + block] = 1;
            memcpy(fixture.ciso + written, blocks + BLOCK_SIZE * block, BLOCK_SIZE);
            written += BLOCK_SIZE;
        }
    }
    fixture.size = written;
}

static void open_views(XdDisc *disc, XdFsys *fsys, XdSourceProfile profile)
{
    XdDiscFormat format = fixture.is_ciso ? XD_DISC_CISO : XD_DISC_ISO;
    uint64_t effective = fixture.is_ciso ? LOGICAL_BASE + ARCHIVE_SIZE : XD_DISC_SIZE_UNSPECIFIED;
    CHECK(xd_disc_open(disc, path, profile, format, effective).code == XD_DISC_OK);
    CHECK(xd_fsys_open(fsys, disc, fixture.base, fixture.archive_size, NULL).code == XD_FSYS_OK);
    fixture.meter_reads = true;
}

static void close_views(XdDisc *disc, XdFsys *fsys)
{
    xd_fsys_close(fsys);
    xd_disc_close(disc);
    CHECK(!fixture.handle.open);
}

typedef struct Output {
    size_t count;
    bool signal_external_change;
} Output;

static bool consume(void *context, const unsigned char *bytes, size_t count)
{
    Output *output = context;
    CHECK(count > 0 && count <= EXPANDED - output->count);
    for (size_t i = 0; i < count; ++i) {
        CHECK(bytes[i] == 'x');
    }
    output->count += count;
    if (output->signal_external_change && output->count == EXPANDED) {
        /* Simulate an external change detected only after the final token. */
        fixture.changed = true;
    }
    return true;
}

static void successful_decode(XdFsys *fsys, XdDisc *disc, bool stable)
{
    Output output = {0};
    XdLzssSink sink = {consume, &output, EXPANDED};
    XdLzssFsysResult result = xd_lzss_decode_member(fsys, disc, 0, stable, sink, limits);
    CHECK(result.code == XD_LZSS_FSYS_OK && output.count == EXPANDED);
    CHECK(result.decode.code == XD_LZSS_OK && result.decode.consumed == STORED &&
          result.decode.produced == EXPANDED && result.decode.tokens == TOKENS &&
          result.decode.header.reserved == OPAQUE);
}

static void container_cases(void)
{
    XdDisc disc = XD_DISC_INIT;
    XdFsys fsys = XD_FSYS_INIT;
    make_archive();
    open_views(&disc, &fsys, XD_SOURCE_REQUIRE_STABLE);
    XdFsysMember actual;
    CHECK(xd_fsys_member(&fsys, 0, &actual).code == XD_FSYS_OK &&
          actual.disc_offset == HIGH_BASE + MEMBER_START);
    successful_decode(&fsys, &disc, true);
    CHECK(fixture.member_reads == 3);
    close_views(&disc, &fsys);

    make_archive();
    make_ciso(BLOCK_COUNT);
    open_views(&disc, &fsys, XD_SOURCE_DIAGNOSTIC);
    successful_decode(&fsys, &disc, false);
    CHECK(fixture.member_reads > 64);
    XdLzssSink discard = {NULL, NULL, EXPANDED};
    unsigned int before = fixture.member_reads;
    CHECK(xd_lzss_decode_member(&fsys, &disc, 1, false, discard, limits).code == XD_LZSS_FSYS_NOT_LZSS);
    CHECK(xd_lzss_decode_member(&fsys, &disc, 2, false, discard, limits).fsys_error.code == XD_FSYS_OUT_OF_RANGE);
    CHECK(xd_lzss_decode_member(NULL, &disc, 0, false, discard, limits).code == XD_LZSS_FSYS_INVALID_ARGUMENT);
    CHECK(fixture.member_reads == before);
    close_views(&disc, &fsys);

    make_archive();
    make_ciso(8);
    open_views(&disc, &fsys, XD_SOURCE_DIAGNOSTIC);
    CHECK(xd_fsys_member(&fsys, 0, &actual).code == XD_FSYS_OK &&
          actual.coverage == XD_FSYS_MIXED && actual.compression == XD_FSYS_LZSS);
    CHECK(xd_lzss_decode_member(&fsys, &disc, 0, false, discard, limits).code == XD_LZSS_FSYS_NOT_STORED);
    CHECK(fixture.member_reads == 0);
    close_views(&disc, &fsys);
    puts("Bounded FSYS coverage, CISO stored boundaries and holes, flat source above 4 GiB PASS");
}

static void source_failure(XdLzssFsysResult result, XdLzssFsysCode code, XdSourceResult cause)
{
    CHECK(result.code == code);
    XdDiscResult disc = code == XD_LZSS_FSYS_VIEW_ERROR ? result.fsys_error.disc_error : result.disc_error;
    CHECK(disc.code == XD_DISC_SOURCE_ERROR && disc.source_error == cause);
}

static bool consume_window_output(void *context, const unsigned char *bytes, size_t count)
{
    size_t *written = context;
    CHECK(count > 0 && count <= WINDOW_EXPANDED - *written);
    for (size_t i = 0; i < count; ++i) {
        size_t position = *written + i;
        if (position < 4) {
            position = 0;
        } else if (position >= CROSSING_OUTPUT && position < CROSSING_OUTPUT + 18) {
            /* The fixture copies a known seven-byte slice repeatedly. */
            position = CROSSING_OUTPUT - 7 + (position - CROSSING_OUTPUT) % 7;
        }
        CHECK(bytes[i] == position_byte(position));
    }
    *written += count;
    return true;
}

static void multiple_windows(bool fail)
{
    static const ReadSpan expected[] = {
        {0, 16}, {16, READ_WINDOW}, {4111, READ_WINDOW}, {8207, READ_WINDOW}, {12303, 90}
    };
    XdDisc disc = XD_DISC_INIT;
    XdFsys fsys = XD_FSYS_INIT;
    make_window_archive();
    open_views(&disc, &fsys, XD_SOURCE_DIAGNOSTIC);
    if (fail) {
        fixture.fault = READ_ERROR;
        fixture.fault_at = MEMBER_START + 8207;
    }
    size_t written = 0;
    XdLzssSink sink = {consume_window_output, &written, WINDOW_EXPANDED};
    XdLzssFsysResult result = xd_lzss_decode_member(&fsys, &disc, 0, false, sink, limits);
    XdLzssResult decode = result.decode;
    CHECK(decode.header.stored_size == WINDOW_STORED && decode.header.expanded_size == WINDOW_EXPANDED);
    CHECK(decode.produced == written && decode.trailing == 0);
    if (fail) {
        source_failure(result, XD_LZSS_FSYS_DISC_ERROR, XD_SOURCE_READ_IO);
        CHECK(decode.code == XD_LZSS_READ_ERROR && fixture.injected_reads == 1);
        CHECK(decode.consumed == 8207 && decode.produced == 7298 && decode.tokens == 7279);
    } else {
        CHECK(result.code == XD_LZSS_FSYS_OK && decode.code == XD_LZSS_OK);
        CHECK(decode.consumed == WINDOW_STORED && decode.produced == WINDOW_EXPANDED &&
              decode.tokens == WINDOW_TOKENS);
    }
    CHECK(fixture.member_reads == (fail ? 4u : 5u));
    for (unsigned int i = 0; i < fixture.member_reads; ++i) {
        CHECK(fixture.windows[i].offset == expected[i].offset && fixture.windows[i].size == expected[i].size);
        printf("LZSS window read %u: member offset %llu, size %zu%s\n", i + 1,
               (unsigned long long)fixture.windows[i].offset, fixture.windows[i].size,
               fail && i == fixture.member_reads - 1u ? " (READ_IO)" : "");
    }
    printf("LZSS multwindow: stored=%u expanded=%u window=%u consumed=%u produced=%u tokens=%u %s\n",
           (unsigned int)WINDOW_STORED, (unsigned int)WINDOW_EXPANDED, (unsigned int)READ_WINDOW,
           (unsigned int)decode.consumed, (unsigned int)decode.produced, (unsigned int)decode.tokens,
           fail ? "read failure PASS" : "exact output PASS");
    close_views(&disc, &fsys);
}

static void fault_cases(void)
{
    XdDisc disc = XD_DISC_INIT;
    XdFsys fsys = XD_FSYS_INIT;
    XdLzssSink discard = {NULL, NULL, EXPANDED};
    make_archive();
    open_views(&disc, &fsys, XD_SOURCE_TRY_READ_LEASE);
    source_failure(xd_lzss_decode_member(&fsys, &disc, 0, true, discard, limits),
                   XD_LZSS_FSYS_VIEW_ERROR, XD_SOURCE_UNSTABLE);
    CHECK(fixture.member_reads == 0);
    successful_decode(&fsys, &disc, false);
    fixture_be32(fixture.archive + MEMBER_START + 12, OPAQUE + 1u);
    XdLzssFsysResult result = xd_lzss_decode_member(&fsys, &disc, 0, false, discard, limits);
    CHECK(result.code == XD_LZSS_FSYS_DECODE_ERROR && result.decode.code == XD_LZSS_METADATA_MISMATCH &&
          result.decode.consumed == 16 && result.decode.produced == 0);
    fixture_be32(fixture.archive + MEMBER_START + 12, OPAQUE);
    XdLzssLimits low = {STORED, EXPANDED - 1, TOKENS};
    unsigned int before = fixture.member_reads;
    result = xd_lzss_decode_member(&fsys, &disc, 0, false, discard, low);
    CHECK(result.code == XD_LZSS_FSYS_DECODE_ERROR && result.decode.code == XD_LZSS_LIMIT_EXCEEDED &&
          fixture.member_reads == before + 1);
    close_views(&disc, &fsys);

    for (Fault fault = READ_ERROR; fault <= CHANGE_DURING_READ; ++fault) {
        make_archive();
        open_views(&disc, &fsys, XD_SOURCE_DIAGNOSTIC);
        fixture.fault = fault;
        result = xd_lzss_decode_member(&fsys, &disc, 0, false, discard, limits);
        if (fault == CHANGE_DURING_READ) {
            source_failure(result, XD_LZSS_FSYS_VIEW_ERROR, XD_SOURCE_CHANGED);
            fixture.changed = false;
            source_failure(xd_lzss_decode_member(&fsys, &disc, 0, false, discard, limits),
                           XD_LZSS_FSYS_VIEW_ERROR, XD_SOURCE_CHANGED);
        } else {
            XdSourceResult cause = fault == READ_ERROR ? XD_SOURCE_READ_IO : XD_SOURCE_TRUNCATED;
            source_failure(result, XD_LZSS_FSYS_DISC_ERROR, cause);
        }
        CHECK(result.decode.code == XD_LZSS_READ_ERROR && result.decode.produced == 0);
        CHECK(fixture.injected_reads == (fault == SHORT_EOF ? 2u : 1u));
        close_views(&disc, &fsys);
    }

    make_archive();
    open_views(&disc, &fsys, XD_SOURCE_DIAGNOSTIC);
    Output output = {.signal_external_change = true};
    XdLzssSink sink = {consume, &output, EXPANDED};
    result = xd_lzss_decode_member(&fsys, &disc, 0, false, sink, limits);
    source_failure(result, XD_LZSS_FSYS_VIEW_ERROR, XD_SOURCE_CHANGED);
    CHECK(result.decode.code == XD_LZSS_OK && output.count == EXPANDED);
    close_views(&disc, &fsys);
    puts("FSYS quotas, changed metadata, read errors, short EOF, assurance and terminal invalidation PASS");
}

int main(int argc, char **argv)
{
    CHECK(argc == 2);
    if (strcmp(argv[1], "container") == 0) {
        container_cases();
        multiple_windows(false);
    } else {
        CHECK(strcmp(argv[1], "faults") == 0);
        fault_cases();
        multiple_windows(true);
    }
    return EXIT_SUCCESS;
}
