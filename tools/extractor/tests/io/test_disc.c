/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
#include "xd_disc.h"
#include "xd_test.h"

#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <wchar.h>
typedef HANDLE TestFile;
#define NATIVE(text) L##text
#else
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
typedef int TestFile;
#define NATIVE(text) text
#endif

enum {
    PATH_SIZE = 2048,
    HEADER_SIZE = 32768,
    MAP_SIZE = 32760,
    SMALL_BLOCK = 11,
    LOGICAL_BLOCKS = 6,
    LARGE_BLOCK = 2097152,
    NKIT_SIZE = 576
};

typedef struct TestPath {
    XdSourcePath name[PATH_SIZE];
} TestPath;

static TestPath path(const XdSourcePath *leaf)
{
    TestPath result;
#ifdef _WIN32
    DWORD length = GetCurrentDirectoryW(PATH_SIZE, result.name);
    CHECK(length > 0 && (size_t)length + wcslen(leaf) + 2 < PATH_SIZE);
    result.name[length++] = L'\\';
    memcpy(result.name + length, leaf, (wcslen(leaf) + 1) * sizeof(*leaf));
#else
    CHECK(getcwd(result.name, sizeof(result.name)) != NULL);
    size_t length = strlen(result.name);
    CHECK(length + strlen(leaf) + 2 < PATH_SIZE);
    result.name[length++] = '/';
    memcpy(result.name + length, leaf, strlen(leaf) + 1);
#endif
    return result;
}

static TestFile file_open(const TestPath *name, bool create)
{
#ifdef _WIN32
    HANDLE file = CreateFileW(name->name, GENERIC_READ | GENERIC_WRITE,
                              FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL,
                              create ? CREATE_NEW : OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    CHECK(file != INVALID_HANDLE_VALUE);
#else
    int flags = O_RDWR | O_CLOEXEC | (create ? O_CREAT | O_EXCL : 0);
    int file = open(name->name, flags, 0600);
    CHECK(file != -1);
#endif
    return file;
}

static void file_close(TestFile file)
{
#ifdef _WIN32
    CHECK(CloseHandle(file));
#else
    CHECK(close(file) == 0);
#endif
}

static void remove_fixture(const TestPath *name)
{
#ifdef _WIN32
    CHECK(DeleteFileW(name->name));
#else
    CHECK(unlink(name->name) == 0);
#endif
}

#ifdef _WIN32
static void seek_file(TestFile file, uint64_t offset)
{
    CHECK(offset <= (uint64_t)INT64_MAX);
    LARGE_INTEGER target;
    target.QuadPart = (LONGLONG)offset;
    CHECK(SetFilePointerEx(file, target, NULL, FILE_BEGIN));
}
#endif

static void put(TestFile file, uint64_t offset, const void *bytes, size_t count)
{
    if (count == 0) {
        return;
    }
    CHECK(offset <= (uint64_t)INT64_MAX && count <= HEADER_SIZE);
#ifdef _WIN32
    DWORD written = 0;
    seek_file(file, offset);
    CHECK(WriteFile(file, bytes, (DWORD)count, &written, NULL) && (size_t)written == count);
#else
    CHECK(pwrite(file, bytes, count, (off_t)offset) == (ssize_t)count);
#endif
}

static void set_size(TestFile file, uint64_t size)
{
    CHECK(size <= (uint64_t)INT64_MAX);
#ifdef _WIN32
    seek_file(file, size);
    CHECK(SetEndOfFile(file));
#else
    CHECK(ftruncate(file, (off_t)size) == 0);
#endif
}

static void create_flat(const TestPath *name, const void *bytes, size_t count)
{
    TestFile file = file_open(name, true);
    put(file, 0, bytes, count);
    file_close(file);
}

static void put_le32(unsigned char *bytes, uint32_t value)
{
    for (size_t i = 0; i < 4; ++i) {
        bytes[i] = (unsigned char)(value & UINT32_C(0xff));
        value >>= 8;
    }
}

static void put_be64(unsigned char *bytes, uint64_t value)
{
    for (size_t i = 8; i > 0; --i) {
        bytes[i - 1] = (unsigned char)(value & UINT64_C(0xff));
        value >>= 8;
    }
}

static void ciso_header(unsigned char *header, uint32_t block)
{
    memset(header, 0, HEADER_SIZE);
    memcpy(header, "CISO", 4);
    put_le32(header + 4, block);
}

static XdDiscResult open_view(XdDisc *disc, const TestPath *name, XdDiscFormat backend,
                               uint64_t length)
{
    return xd_disc_open(disc, name->name, XD_SOURCE_DIAGNOSTIC, backend, length);
}

static uint32_t random_value(uint32_t *seed)
{
    *seed = *seed * UINT32_C(1664525) + UINT32_C(1013904223);
    return *seed;
}

static void make_pair(const TestPath *iso, const TestPath *ciso, unsigned int presence,
                      unsigned char *expected, size_t size)
{
    unsigned char header[HEADER_SIZE];
    ciso_header(header, SMALL_BLOCK);
    TestFile packed = file_open(ciso, true);
    uint64_t append = HEADER_SIZE;
    for (unsigned int i = 0; i < LOGICAL_BLOCKS; ++i) {
        bool stored = (presence & (1u << i)) != 0;
        header[8 + i] = stored ? 1 : 0;
        unsigned char block[SMALL_BLOCK];
        for (size_t j = 0; j < SMALL_BLOCK; ++j) {
            /* Materialize original logical bytes. Packing merely appends
             * selected blocks in order and never shares the reader's index.
             */
            block[j] = stored ? (unsigned char)(1u + 13u * i + j) : 0;
            size_t index = (size_t)i * SMALL_BLOCK + j;
            if (index < size) {
                expected[index] = block[j];
            }
        }
        if (stored) {
            put(packed, append, block, sizeof(block));
            append += sizeof(block);
        }
    }
    const unsigned char opaque[] = {0xfe, 0x11, 0x34};
    put(packed, append, opaque, sizeof(opaque));
    put(packed, 0, header, sizeof(header));
    file_close(packed);
    create_flat(iso, expected, size);
}

static void compare_reads(XdDisc *iso, XdDisc *ciso, const unsigned char *expected,
                           size_t start, size_t count)
{
    unsigned char flat[LOGICAL_BLOCKS * SMALL_BLOCK];
    unsigned char packed[LOGICAL_BLOCKS * SMALL_BLOCK];
    CHECK(count <= sizeof(flat));
    memset(flat, 0xcc, sizeof(flat));
    memset(packed, 0xcc, sizeof(packed));
    CHECK(xd_disc_read_exact(iso, start, count, flat, sizeof(flat)).code == XD_DISC_OK);
    CHECK(xd_disc_read_exact(ciso, start, count, packed, sizeof(packed)).code == XD_DISC_OK);
    CHECK(memcmp(flat, expected + start, count) == 0);
    CHECK(memcmp(packed, expected + start, count) == 0);
    CHECK(count == sizeof(flat) || (flat[count] == 0xcc && packed[count] == 0xcc));
}

static void test_differential(void)
{
    const unsigned int masks[] = {0x3f, 0x15, 0x21, 0x08, 0x1e, 0, 0x37};
    const size_t size = LOGICAL_BLOCKS * SMALL_BLOCK - 3;
    uint32_t random = UINT32_C(0x29118877);
    unsigned int comparisons = 0;
    TestPath iso = path(NATIVE("disc-flat.bin"));
    TestPath ciso = path(NATIVE("disc-packed.bin"));
    for (size_t fixture = 0; fixture < sizeof(masks) / sizeof(masks[0]); ++fixture) {
        unsigned char expected[LOGICAL_BLOCKS * SMALL_BLOCK];
        make_pair(&iso, &ciso, masks[fixture], expected, size);
        XdDisc flat = XD_DISC_INIT;
        XdDisc packed = XD_DISC_INIT;
        CHECK(open_view(&flat, &iso, XD_DISC_AUTO, XD_DISC_SIZE_UNSPECIFIED).code ==
              XD_DISC_UNKNOWN_FORMAT);
        CHECK(open_view(&flat, &iso, XD_DISC_ISO, XD_DISC_SIZE_UNSPECIFIED).code == XD_DISC_OK);
        CHECK(open_view(&packed, &ciso, XD_DISC_ISO, XD_DISC_SIZE_UNSPECIFIED).code ==
              XD_DISC_FORMAT_MISMATCH);
        CHECK(open_view(&packed, &ciso, XD_DISC_AUTO, XD_DISC_SIZE_UNSPECIFIED).code ==
              XD_DISC_AMBIGUOUS_LAYOUT);
        CHECK(open_view(&packed, &ciso, XD_DISC_AUTO, size).code == XD_DISC_OK);

        XdDiscInfo info;
        CHECK(xd_disc_info(&flat, &info).code == XD_DISC_OK);
        CHECK(info.format == XD_DISC_ISO && info.logical_size == size && info.source.size == size);
        CHECK(xd_disc_info(&packed, &info).code == XD_DISC_OK);
        CHECK(info.format == XD_DISC_CISO && info.logical_size == size && info.block_size == SMALL_BLOCK);
        CHECK(info.map_capacity == UINT64_C(32760) * SMALL_BLOCK && info.suffix_size == 3);
        CHECK(info.suffix == XD_DISC_SUFFIX_OPAQUE && info.source.assurance == XD_SOURCE_UNVERIFIED);
        CHECK(info.source.size == info.mapped_physical_end + 3);
        CHECK(info.mapped_physical_end == HEADER_SIZE + (uint64_t)info.blocks_present * SMALL_BLOCK);
        CHECK(xd_disc_check(&packed, true).source_error == XD_SOURCE_UNSTABLE);

        compare_reads(&flat, &packed, expected, 0, size);
        compare_reads(&flat, &packed, expected, 1, size - 2);
        comparisons += 2;
        for (size_t b = 0; b < LOGICAL_BLOCKS; ++b) {
            size_t start = b * SMALL_BLOCK;
            XdDiscCoverage coverage;
            CHECK(xd_disc_coverage(&packed, start, &coverage).code == XD_DISC_OK);
            CHECK(coverage.kind == ((masks[fixture] & (1u << b)) != 0
                                      ? XD_DISC_STORED : XD_DISC_VIRTUAL_ZERO));
            CHECK(coverage.length == (uint64_t)(b + 1 == LOGICAL_BLOCKS
                                                     ? SMALL_BLOCK - 3 : SMALL_BLOCK));
            CHECK(!coverage.nkit_padding_hint);
            if (b != 0) {
                compare_reads(&flat, &packed, expected, start - 1, 3);
                ++comparisons;
            }
        }
        for (unsigned int i = 0; i < 512; ++i) {
            size_t offset = random_value(&random) % (size + 1);
            size_t length = random_value(&random) % (size - offset + 1);
            compare_reads(&flat, &packed, expected, offset, length);
            compare_reads(&flat, &packed, expected, offset, length);
            comparisons += 2;
        }
        CHECK(xd_disc_read_exact(&packed, size, 0, NULL, 0).code == XD_DISC_OK);
        CHECK(xd_disc_read_exact(&packed, size + 1, 0, NULL, 0).code == XD_DISC_OUT_OF_RANGE);
        unsigned char untouched = 0xe7;
        CHECK(xd_disc_read_exact(&packed, size - 1, 2, &untouched, 1).code == XD_DISC_OUT_OF_RANGE);
        CHECK(xd_disc_read_exact(&packed, 0, 2, &untouched, 1).code == XD_DISC_INVALID_ARGUMENT);
        CHECK(xd_disc_read_exact(&flat, 0, 2, &untouched, 1).code == XD_DISC_INVALID_ARGUMENT);
        CHECK(xd_disc_read_exact(&packed, UINT64_MAX - 1, 3, &untouched, 1).code == XD_DISC_OVERFLOW);
        CHECK(untouched == 0xe7);
        xd_disc_close(&flat);
        xd_disc_close(&packed);
        xd_disc_close(&packed);
        remove_fixture(&iso);
        remove_fixture(&ciso);
    }
    CHECK(comparisons == 7217);
    printf("Differential seed 0x29118877: %u exact windows compared with independent logical bytes.\n",
           comparisons);
}

static void malformed_fixtures(void)
{
    TestPath name = path(NATIVE("disc-malformed.bin"));
    const uint64_t logical_size = 32;
    uint32_t random = UINT32_C(0xc1500214);
    unsigned char header[HEADER_SIZE];
    enum { CASES = 320 };
    for (unsigned int i = 0; i < CASES; ++i) {
        uint32_t value = random_value(&random);
        ciso_header(header, 4);
        size_t bytes = sizeof(header);
        unsigned char body[8] = {0};
        size_t body_size = 0;
        uint64_t limit = logical_size;
        XdDiscCode expected = XD_DISC_MALFORMED;
        switch (i % 8) {
        case 0:
            bytes = 4u + value % (HEADER_SIZE - 4u);
            break;
        case 1:
            put_le32(header + 4, 0);
            break;
        case 2:
            put_le32(header + 4, value | UINT32_C(0x80000000));
            expected = XD_DISC_UNSUPPORTED;
            break;
        case 3:
            header[8u + value % MAP_SIZE] = (unsigned char)(2u + (value >> 16) % 254u);
            break;
        case 4:
            header[8] = 1;
            header[9] = 1;
            body_size = value % sizeof(body);
            break;
        case 5:
            header[sizeof(header) - 1] = 1;
            body_size = 4;
            expected = XD_DISC_AMBIGUOUS_LAYOUT;
            break;
        case 6:
            header[3] = 'X';
            expected = XD_DISC_UNKNOWN_FORMAT;
            break;
        case 7:
            limit = UINT64_C(32760) * 4 + 1;
            expected = XD_DISC_AMBIGUOUS_LAYOUT;
            break;
        }
        TestFile file = file_open(&name, true);
        put(file, 0, header, bytes);
        put(file, sizeof(header), body, body_size);
        file_close(file);
        XdDisc disc = XD_DISC_INIT;
        CHECK(open_view(&disc, &name, XD_DISC_AUTO, limit).code == expected);
        XdDiscInfo info;
        CHECK(xd_disc_info(&disc, &info).code == XD_DISC_BAD_STATE);
        xd_disc_close(&disc);
        remove_fixture(&name);
    }
    printf("Malformed seed 0xc1500214: %u cases, header <= %u bytes, body <= 7 bytes.\n",
           (unsigned int)CASES, (unsigned int)HEADER_SIZE);

    const unsigned char bad_magic[] = {'C', 'I', 'S'};
    create_flat(&name, bad_magic, sizeof(bad_magic));
    XdDisc disc = XD_DISC_INIT;
    CHECK(open_view(&disc, &name, XD_DISC_AUTO, logical_size).code == XD_DISC_UNKNOWN_FORMAT);
    CHECK(open_view(&disc, &name, XD_DISC_CISO, logical_size).code == XD_DISC_MALFORMED);
    CHECK(open_view(&disc, &name, XD_DISC_ISO, XD_DISC_SIZE_UNSPECIFIED).code == XD_DISC_OK);
    xd_disc_close(&disc);
    remove_fixture(&name);
}

static void write_nkit(const TestPath *name, const unsigned char *suffix, size_t bytes,
                       bool present)
{
    unsigned char header[HEADER_SIZE];
    ciso_header(header, LARGE_BLOCK);
    header[8] = present ? 1 : 0;
    TestFile file = file_open(name, true);
    put(file, 0, header, sizeof(header));
    uint64_t at = HEADER_SIZE;
    if (present) {
        at += LARGE_BLOCK;
        set_size(file, at);
    }
    put(file, at, suffix, bytes);
    file_close(file);
}

static void verify_nkit(const TestPath *name, size_t tail_size, XdDiscSuffix suffix, bool present,
                        bool fields_available)
{
    XdDisc disc = XD_DISC_INIT;
    uint64_t limit = UINT64_C(2) * LARGE_BLOCK + 5;
    CHECK(open_view(&disc, name, XD_DISC_CISO, limit).code == XD_DISC_OK);
    XdDiscInfo info;
    CHECK(xd_disc_info(&disc, &info).code == XD_DISC_OK);
    CHECK(info.logical_size == limit && info.suffix_size == tail_size && info.suffix == suffix);
    CHECK(info.mapped_physical_end == HEADER_SIZE + (present ? LARGE_BLOCK : 0));
    CHECK(info.nkit.fields_available == fields_available);
    if (fields_available) {
        CHECK(info.nkit.header_size == 68 && info.nkit.flags == 0x5f);
        CHECK(info.nkit.declared_crc32 == UINT32_C(0x92000000));
        CHECK(info.nkit.declared_md5[0] == 0x2a && info.nkit.declared_sha1[19] == 0x73);
        CHECK(info.nkit.declared_xxh64 == UINT64_C(0x1234));
    }
    XdDiscCoverage coverage;
    CHECK(xd_disc_coverage(&disc, LARGE_BLOCK, &coverage).code == XD_DISC_OK);
    CHECK(coverage.kind == XD_DISC_VIRTUAL_ZERO);
    CHECK(coverage.nkit_padding_hint == (suffix == XD_DISC_SUFFIX_NKIT_V2));
    unsigned char bytes[8] = {0x33};
    const unsigned char zero[8] = {0};
    CHECK(xd_disc_read_exact(&disc, LARGE_BLOCK - 3u, sizeof(bytes), bytes, sizeof(bytes)).code ==
          XD_DISC_OK);
    CHECK(memcmp(bytes, zero, sizeof(bytes)) == 0);
    CHECK(xd_disc_read_exact(&disc, limit - 5, 5, bytes, sizeof(bytes)).code == XD_DISC_OK);
    CHECK(xd_disc_read_exact(&disc, limit, 1, bytes, sizeof(bytes)).code == XD_DISC_OUT_OF_RANGE);
    if (suffix == XD_DISC_SUFFIX_NKIT_V2) {
        CHECK(info.nkit.declared_size == limit);
        CHECK(info.nkit.padding_marked_blocks == 1 && info.nkit.unmarked_omitted_blocks == 2);
        CHECK(xd_disc_coverage(&disc, limit - 2, &coverage).code == XD_DISC_OK);
        CHECK(coverage.length == 2 && !coverage.nkit_padding_hint);
    }
    xd_disc_close(&disc);
    remove_fixture(name);
}

static void test_suffix(void)
{
    TestPath name = path(NATIVE("disc-suffix.bin"));
    unsigned char nkit[NKIT_SIZE] = {0};
    memcpy(nkit, "NKIT  v2", 8);
    nkit[9] = 68;
    nkit[11] = 0x5f;
    put_be64(nkit + 12, UINT64_C(2) * LARGE_BLOCK + 5);
    nkit[20] = 0x92;
    nkit[24] = 0x2a;
    nkit[59] = 0x73;
    put_be64(nkit + 60, UINT64_C(0x1234));
    nkit[68] = 0x40; /* Block 1 is marked as virtual padding. */

    write_nkit(&name, nkit, 0, false);
    verify_nkit(&name, 0, XD_DISC_SUFFIX_NONE, false, false);
    write_nkit(&name, nkit, sizeof(nkit), false);
    verify_nkit(&name, sizeof(nkit), XD_DISC_SUFFIX_NKIT_V2, false, true);
    const size_t cuts[] = {5, 8, 11, 12, 67, 575};
    for (size_t i = 0; i < sizeof(cuts) / sizeof(cuts[0]); ++i) {
        write_nkit(&name, nkit, cuts[i], false);
        verify_nkit(&name, cuts[i], XD_DISC_SUFFIX_NKIT_TRUNCATED, false, false);
    }
    nkit[9] = 69;
    write_nkit(&name, nkit, sizeof(nkit), false);
    verify_nkit(&name, sizeof(nkit), XD_DISC_SUFFIX_NKIT_INCONSISTENT, false, false);
    nkit[9] = 68;
    nkit[11] = 0x3f;
    write_nkit(&name, nkit, sizeof(nkit), false);
    verify_nkit(&name, sizeof(nkit), XD_DISC_SUFFIX_NKIT_UNSUPPORTED, false, false);
    nkit[11] = 0x5f;
    nkit[7] = '3';
    write_nkit(&name, nkit, sizeof(nkit), false);
    verify_nkit(&name, sizeof(nkit), XD_DISC_SUFFIX_NKIT_UNSUPPORTED, false, false);
    nkit[7] = '2';
    nkit[68] = 0x10; /* Mark outside the effective end. */
    write_nkit(&name, nkit, sizeof(nkit), false);
    verify_nkit(&name, sizeof(nkit), XD_DISC_SUFFIX_NKIT_INCONSISTENT, false, true);
    nkit[68] = 0x80; /* Mark an actually stored block. */
    write_nkit(&name, nkit, sizeof(nkit), true);
    verify_nkit(&name, sizeof(nkit), XD_DISC_SUFFIX_NKIT_INCONSISTENT, true, true);
    nkit[68] = 0x40;
    put_be64(nkit + 12, 19);
    write_nkit(&name, nkit, sizeof(nkit), false);
    verify_nkit(&name, sizeof(nkit), XD_DISC_SUFFIX_NKIT_INCONSISTENT, false, true);
}

static void test_empty_and_changed(void)
{
    XdDisc disc;
    xd_disc_init(&disc);
    TestPath name = path(NATIVE("disc-empty.bin"));
    unsigned char dest = 0x8e;
    CHECK(open_view(&disc, &name, XD_DISC_ISO, XD_DISC_SIZE_UNSPECIFIED).source_error ==
          XD_SOURCE_NOT_FOUND);
    create_flat(&name, NULL, 0);
    CHECK(open_view(&disc, &name, XD_DISC_AUTO, XD_DISC_SIZE_UNSPECIFIED).code ==
          XD_DISC_UNKNOWN_FORMAT);
    CHECK(open_view(&disc, &name, XD_DISC_ISO, XD_DISC_SIZE_UNSPECIFIED).code == XD_DISC_OK);
    CHECK(open_view(&disc, &name, XD_DISC_ISO, XD_DISC_SIZE_UNSPECIFIED).code == XD_DISC_BAD_STATE);
    XdDiscInfo info;
    CHECK(xd_disc_info(&disc, &info).code == XD_DISC_OK);
    CHECK(info.format == XD_DISC_ISO && info.logical_size == 0 && info.source.size == 0);
    CHECK(xd_disc_read_exact(&disc, 0, 0, NULL, 0).code == XD_DISC_OK);
    CHECK(xd_disc_read_exact(&disc, 0, 1, &dest, 1).code == XD_DISC_OUT_OF_RANGE);
    xd_disc_close(&disc);
    remove_fixture(&name);

    unsigned char header[HEADER_SIZE];
    ciso_header(header, 4);
    create_flat(&name, header, sizeof(header));
    CHECK(open_view(&disc, &name, XD_DISC_CISO, 0).code == XD_DISC_OK);
    CHECK(xd_disc_read_exact(&disc, 0, 0, NULL, 0).code == XD_DISC_OK);
    xd_disc_close(&disc);
    CHECK(open_view(&disc, &name, XD_DISC_CISO, 32).code == XD_DISC_OK);
    CHECK(xd_disc_read_exact(&disc, 8, 1, &dest, 1).code == XD_DISC_OK && dest == 0);
    TestFile writer = file_open(&name, false);
    set_size(writer, HEADER_SIZE + 1);
    file_close(writer);
    dest = 0x8e;
    XdDiscResult read = xd_disc_read_exact(&disc, 8, 1, &dest, 1);
    CHECK(read.code == XD_DISC_SOURCE_ERROR && read.source_error == XD_SOURCE_CHANGED);
    CHECK(dest == 0x8e);
    CHECK(xd_disc_read_exact(&disc, 8, 0, NULL, 0).source_error == XD_SOURCE_CHANGED);
    CHECK(xd_disc_info(&disc, &info).source_error == XD_SOURCE_CHANGED);
    xd_disc_close(&disc);
    CHECK(open_view(&disc, &name, XD_DISC_ISO, XD_DISC_SIZE_UNSPECIFIED).code ==
          XD_DISC_FORMAT_MISMATCH);
    remove_fixture(&name);
}

static void test_map_limits(void)
{
    unsigned char header[HEADER_SIZE];
    unsigned char data[MAP_SIZE];
    TestPath name = path(NATIVE("disc-map-limit.bin"));
    ciso_header(header, 1);
    memset(header + 8, 1, MAP_SIZE);
    memset(data, 0x53, sizeof(data));
    data[sizeof(data) - 1] = 0x8b;
    TestFile file = file_open(&name, true);
    put(file, 0, header, sizeof(header));
    put(file, HEADER_SIZE, data, sizeof(data));
    file_close(file);
    XdDisc disc = XD_DISC_INIT;
    CHECK(open_view(&disc, &name, XD_DISC_CISO, MAP_SIZE).code == XD_DISC_OK);
    XdDiscInfo info;
    CHECK(xd_disc_info(&disc, &info).code == XD_DISC_OK);
    CHECK(info.blocks_present == MAP_SIZE && info.stored_logical_end == MAP_SIZE);
    CHECK(info.map_capacity == MAP_SIZE && info.suffix == XD_DISC_SUFFIX_NONE);
    unsigned char last = 0;
    CHECK(xd_disc_read_exact(&disc, MAP_SIZE - 1, 1, &last, 1).code == XD_DISC_OK && last == 0x8b);
    xd_disc_close(&disc);
    CHECK(open_view(&disc, &name, XD_DISC_CISO, UINT64_MAX - 1).code == XD_DISC_AMBIGUOUS_LAYOUT);
    remove_fixture(&name);

    /* A high logical block needs only one physical block and a small header. */
    const uint64_t edge = UINT64_C(0x100000000);
    const unsigned char marker[] = {7, 9, 5};
    ciso_header(header, LARGE_BLOCK);
    header[8 + 2048] = 1;
    file = file_open(&name, true);
    put(file, 0, header, sizeof(header));
    put(file, HEADER_SIZE, marker, sizeof(marker));
    set_size(file, HEADER_SIZE + LARGE_BLOCK);
    file_close(file);
    CHECK(open_view(&disc, &name, XD_DISC_CISO, edge + sizeof(marker)).code == XD_DISC_OK);
    unsigned char crossed[5] = {0xaa};
    const unsigned char expected[] = {0, 0, 7, 9, 5};
    CHECK(xd_disc_read_exact(&disc, edge - 2, sizeof(crossed), crossed, sizeof(crossed)).code ==
          XD_DISC_OK);
    CHECK(memcmp(crossed, expected, sizeof(expected)) == 0);
    CHECK(xd_disc_info(&disc, &info).code == XD_DISC_OK);
    CHECK(info.stored_logical_end == edge + LARGE_BLOCK && info.logical_size == edge + 3);
    CHECK(xd_disc_read_exact(&disc, edge + 3, 1, crossed, sizeof(crossed)).code ==
          XD_DISC_OUT_OF_RANGE);
    xd_disc_close(&disc);
    remove_fixture(&name);
}

static int test_sparse(void)
{
    TestPath name = path(NATIVE("disc-sparse.bin"));
    TestFile writer = file_open(&name, true);
#ifdef _WIN32
    DWORD returned = 0;
    if (!DeviceIoControl(writer, FSCTL_SET_SPARSE, NULL, 0, NULL, 0, &returned, NULL)) {
        DWORD error = GetLastError();
        file_close(writer);
        remove_fixture(&name);
        CHECK(error == ERROR_NOT_SUPPORTED || error == ERROR_INVALID_FUNCTION);
        return 77;
    }
#else
    set_size(writer, 1024 * 1024);
    struct stat probe;
    CHECK(fstat(writer, &probe) == 0 && probe.st_blocks >= 0);
    if (probe.st_blocks > 128) {
        file_close(writer);
        remove_fixture(&name);
        return 77;
    }
#endif
    const uint64_t offset = UINT64_C(0xffffffff);
    const unsigned char pattern[] = {0x17, 0x82, 0x43};
    const uint64_t last = offset + UINT64_C(0x202);
    put(writer, offset, pattern, sizeof(pattern));
    set_size(writer, last + 1);
#ifndef _WIN32
    struct stat probe_size;
    CHECK(fstat(writer, &probe_size) == 0 && probe_size.st_blocks >= 0);
    uint64_t allocated = (uint64_t)probe_size.st_blocks * UINT64_C(512);
#endif
    file_close(writer);
#ifdef _WIN32
    DWORD high;
    SetLastError(ERROR_SUCCESS);
    DWORD low = GetCompressedFileSizeW(name.name, &high);
    CHECK(low != INVALID_FILE_SIZE || GetLastError() == ERROR_SUCCESS);
    uint64_t allocated = ((uint64_t)high << 32) | low;
#endif
    CHECK(allocated < UINT64_C(1048576));
    printf("Logical ISO sparse physical bytes: %llu.\n", (unsigned long long)allocated);

    XdDisc disc = XD_DISC_INIT;
    CHECK(open_view(&disc, &name, XD_DISC_ISO, XD_DISC_SIZE_UNSPECIFIED).code == XD_DISC_OK);
    XdDiscInfo info;
    CHECK(xd_disc_info(&disc, &info).code == XD_DISC_OK);
    CHECK(info.logical_size == last + 1 && info.source.size == info.logical_size);
    unsigned char got[sizeof(pattern)];
    CHECK(xd_disc_read_exact(&disc, offset, sizeof(got), got, sizeof(got)).code == XD_DISC_OK);
    CHECK(memcmp(got, pattern, sizeof(pattern)) == 0);
    CHECK(xd_disc_read_exact(&disc, last, 1, got, sizeof(got)).code == XD_DISC_OK && got[0] == 0);
    CHECK(xd_disc_read_exact(&disc, last + 1, 0, NULL, 0).code == XD_DISC_OK);
    CHECK(xd_disc_read_exact(&disc, last, 2, got, sizeof(got)).code == XD_DISC_OUT_OF_RANGE);
    xd_disc_close(&disc);
    remove_fixture(&name);
    return EXIT_SUCCESS;
}

int main(int argc, char **argv)
{
    if (argc == 2 && strcmp(argv[1], "sparse") == 0) {
        return test_sparse();
    }
    CHECK(argc == 1);
    test_empty_and_changed();
    test_differential();
    malformed_fixtures();
    test_suffix();
    test_map_limits();
    return EXIT_SUCCESS;
}
