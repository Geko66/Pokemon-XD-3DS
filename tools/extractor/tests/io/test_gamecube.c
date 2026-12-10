/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
#include "gc_fixture.h"
#include "xd_gamecube.h"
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

typedef struct TestPath {
    XdSourcePath text[2048];
} TestPath;

typedef struct CisoLayout {
    uint32_t block;
    bool boot;
    bool last;
    bool truncate;
    bool nkit;
} CisoLayout;

static const CisoLayout full_ciso = {FIX_BLOCK, true, true, false, false};

static TestPath fixture_path(const XdSourcePath *leaf)
{
    TestPath result;
#ifdef _WIN32
    size_t count = GetCurrentDirectoryW((DWORD)(sizeof(result.text) / sizeof(result.text[0])), result.text);
    CHECK(count > 0 && count + wcslen(leaf) + 2 < sizeof(result.text) / sizeof(result.text[0]));
    result.text[count++] = L'\\';
    memcpy(result.text + count, leaf, (wcslen(leaf) + 1) * sizeof(*leaf));
#else
    CHECK(getcwd(result.text, sizeof(result.text)) != NULL);
    size_t count = strlen(result.text);
    CHECK(count + strlen(leaf) + 2 < sizeof(result.text));
    result.text[count++] = '/';
    memcpy(result.text + count, leaf, strlen(leaf) + 1);
#endif
    return result;
}

static TestFile create(const TestPath *path)
{
#ifdef _WIN32
    TestFile file = CreateFileW(path->text, GENERIC_READ | GENERIC_WRITE, 0, NULL,
                                CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    CHECK(file != INVALID_HANDLE_VALUE);
#else
    TestFile file = open(path->text, O_RDWR | O_CLOEXEC | O_CREAT | O_EXCL, 0600);
    CHECK(file >= 0);
#endif
    return file;
}

static void close_fixture(TestFile file)
{
#ifdef _WIN32
    CHECK(CloseHandle(file));
#else
    CHECK(close(file) == 0);
#endif
}

static void remove_fixture(const TestPath *path)
{
#ifdef _WIN32
    CHECK(DeleteFileW(path->text));
#else
    CHECK(unlink(path->text) == 0);
#endif
}

#ifdef _WIN32
static void seek_file(TestFile file, uint64_t position)
{
    LARGE_INTEGER where;
    CHECK(position <= (uint64_t)INT64_MAX);
    where.QuadPart = (LONGLONG)position;
    CHECK(SetFilePointerEx(file, where, NULL, FILE_BEGIN));
}
#endif

static void set_size(TestFile file, uint64_t size)
{
#ifdef _WIN32
    seek_file(file, size);
    CHECK(SetEndOfFile(file));
#else
    CHECK(size <= (uint64_t)INT64_MAX && ftruncate(file, (off_t)size) == 0);
#endif
}

static void write_at(TestFile file, uint64_t position, const void *bytes, size_t count)
{
#ifdef _WIN32
    DWORD written = 0;
    seek_file(file, position);
    CHECK(count <= UINT32_MAX && WriteFile(file, bytes, (DWORD)count, &written, NULL) && written == count);
#else
    CHECK(position <= (uint64_t)INT64_MAX);
    CHECK(pwrite(file, bytes, count, (off_t)position) == (ssize_t)count);
#endif
}

static uint64_t allocation(const TestPath *path)
{
#ifdef _WIN32
    DWORD high;
    SetLastError(ERROR_SUCCESS);
    DWORD low = GetCompressedFileSizeW(path->text, &high);
    CHECK(low != INVALID_FILE_SIZE || GetLastError() == ERROR_SUCCESS);
    return ((uint64_t)high << 32) | low;
#else
    struct stat status;
    CHECK(stat(path->text, &status) == 0 && status.st_blocks >= 0);
    return (uint64_t)status.st_blocks * UINT64_C(512);
#endif
}

static bool sparse_probe(const TestPath *path)
{
    TestFile file = create(path);
#ifdef _WIN32
    DWORD returned = 0;
    if (!DeviceIoControl(file, FSCTL_SET_SPARSE, NULL, 0, NULL, 0, &returned, NULL)) {
        DWORD error = GetLastError();
        close_fixture(file);
        remove_fixture(path);
        CHECK(error == ERROR_NOT_SUPPORTED || error == ERROR_INVALID_FUNCTION);
        return false;
    }
#endif
    set_size(file, UINT64_C(1048576));
    close_fixture(file);
    bool sparse = allocation(path) < UINT64_C(131072);
    remove_fixture(path);
    return sparse;
}

static uint64_t write_iso(const TestPath *path, const GcFixture *fixture, uint64_t length)
{
    TestFile file = create(path);
#ifdef _WIN32
    DWORD returned = 0;
    CHECK(DeviceIoControl(file, FSCTL_SET_SPARSE, NULL, 0, NULL, 0, &returned, NULL));
#endif
    size_t bytes = length < sizeof(fixture->bytes) ? (size_t)length : sizeof(fixture->bytes);
    write_at(file, 0, fixture->bytes, bytes);
    set_size(file, length);
    close_fixture(file);
    uint64_t allocated = allocation(path);
    CHECK(allocated < UINT64_C(1048576));
    return allocated;
}

static void write_ciso(const TestPath *path, const GcFixture *fixture, CisoLayout layout)
{
    unsigned char header[FIX_CISO_HEADER] = {0};
    memcpy(header, "CISO", 4);
    fixture_le32(header + 4, layout.block);
    header[8] = (unsigned char)layout.boot;
    header[8 + FIX_CISO_LAST] = (unsigned char)layout.last;
    TestFile file = create(path);
    write_at(file, 0, header, sizeof(header));
    if (layout.boot) {
        write_at(file, sizeof(header), fixture->bytes, sizeof(fixture->bytes));
    }
    uint64_t length = sizeof(header) + (uint64_t)layout.block * (unsigned)(layout.boot + layout.last);
    set_size(file, layout.truncate ? length - 1 : length);
    if (layout.nkit) {
        /* Syntactically identifiable NKit v2 fields with an invented size.
         * The suffix must never supply GameCube's logical size. */
        unsigned char nkit[576] = {0};
        memcpy(nkit, "NKIT  v2", 8);
        nkit[9] = 68;
        nkit[11] = 0x5f;
        nkit[19] = 2;
        write_at(file, length, nkit, sizeof(nkit));
    }
    close_fixture(file);
}

static XdGcResult open_image(XdGcImage *image, const TestPath *path, XdDiscFormat backend,
                              const XdFstLimits *limits)
{
    return xd_gc_open(image, path->text, XD_SOURCE_DIAGNOSTIC, backend, limits);
}

static void expect_result(XdGcResult result, XdGcCode expected)
{
    if (result.code != expected) {
        fprintf(stderr, "GameCube result %d (disc %d, source %d), expected %d.\n",
                (int)result.code, (int)result.disc_error.code, (int)result.disc_error.source_error,
                (int)expected);
    }
    CHECK(result.code == expected);
}

static void bad_iso(const TestPath *path, const GcFixture *fixture, uint64_t length,
                     const XdFstLimits *policy, XdGcCode expected)
{
    write_iso(path, fixture, length);
    XdGcImage image = XD_GC_IMAGE_INIT;
    expect_result(open_image(&image, path, XD_DISC_ISO, policy), expected);
    CHECK(image.state == NULL);
    xd_gc_close(&image);
    remove_fixture(path);
}

static XdGcInfo image_info(XdGcImage *image)
{
    XdGcInfo info;
    expect_result(xd_gc_info(image, &info), XD_GC_OK);
    return info;
}

static XdFstEntry at(XdGcImage *image, uint32_t index)
{
    XdFstEntry entry;
    expect_result(xd_gc_entry(image, index, &entry), XD_GC_OK);
    return entry;
}

static void test_header(const TestPath *iso)
{
    static const struct {
        char id[7];
        uint8_t revision;
        uint32_t bi2;
        XdGcRegion region;
        XdGcEdition edition;
        bool matches;
    } cases[] = {
        {"GXXP01", 0, 2, XD_GC_REGION_EUROPE, XD_GC_RECOGNIZED_EDITION, true},
        {"GXXE01", 0, 1, XD_GC_REGION_USA, XD_GC_RECOGNIZED_EDITION, true},
        {"GXXJ01", 0, 0, XD_GC_REGION_JAPAN, XD_GC_RECOGNIZED_EDITION, true},
        {"GXXP01", 1, 0, XD_GC_REGION_EUROPE, XD_GC_UNSUPPORTED_REVISION, false},
        {"GXXP02", 0, 2, XD_GC_REGION_UNKNOWN, XD_GC_UNKNOWN_ID, false},
        {"GXXE01", 0, 9, XD_GC_REGION_USA, XD_GC_RECOGNIZED_EDITION, false}
    };
    GcFixture fixture;
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        fixture_init(&fixture, cases[i].id, cases[i].revision, cases[i].bi2);
        fixture.bytes[6] = 1;
        if (i == 0) {
            memset(fixture.bytes + 0x20, 0xff, XD_GC_TITLE_BYTES);
        }
        uint64_t allocated = write_iso(iso, &fixture, XD_GC_NOMINAL_SIZE);
        if (i == 0) {
            printf("Nominal synthetic ISO logical bytes: %llu, allocated: %llu.\n",
                   (unsigned long long)XD_GC_NOMINAL_SIZE, (unsigned long long)allocated);
        }
        XdGcImage image = XD_GC_IMAGE_INIT;
        expect_result(open_image(&image, iso, XD_DISC_ISO, NULL), XD_GC_OK);
        XdGcInfo info = image_info(&image);
        CHECK(memcmp(info.header.disc_id, cases[i].id, 6) == 0 && info.header.disc_number == 1);
        CHECK(info.header.revision == cases[i].revision && info.header.region == cases[i].region &&
              info.header.edition == cases[i].edition && info.bi2_region_code == cases[i].bi2 &&
              info.bi2_matches_id == cases[i].matches);
        CHECK(info.header.title_terminated == (i != 0));
        CHECK(info.header.title_length == (i == 0 ? XD_GC_TITLE_BYTES : 16u));
        CHECK(info.header.title[0] == (i == 0 ? 0xff : 'i'));
        CHECK(info.nominal_size == XD_GC_NOMINAL_SIZE && info.disc.source.size == XD_GC_NOMINAL_SIZE &&
              info.requested_ciso_size == XD_DISC_SIZE_UNSPECIFIED);
        CHECK(info.boot.size == FIX_BOOT_SIZE && info.bi2.offset == FIX_BOOT_SIZE && info.bi2.size == 0x2000);
        CHECK(info.apploader.offset == FIX_APP && info.apploader.size == 0x20 + 16 + 8);
        CHECK(info.dol.offset == FIX_DOL && info.dol.size == 0x108 && info.fst.offset == FIX_FST);
        CHECK(info.fst.size == 12 && info.header.fst_max_size == 20 && info.names.size == 0);
        CHECK(info.counts.entries == 1 && info.counts.directories == 1 && info.counts.files == 0);
        XdFstEntry root = at(&image, 0);
        CHECK(root.type == XD_FST_DIRECTORY && root.name == NULL && root.name_length == 0 &&
              root.parent_index == 0 && root.subtree_end == 1);
        expect_result(xd_gc_entry(&image, 1, &root), XD_GC_OUT_OF_RANGE);
        CHECK(root.type == XD_FST_DIRECTORY && root.subtree_end == 1);
        xd_gc_close(&image);
        remove_fixture(iso);
    }
    fixture_init(&fixture, "GXXP01", 0, 2);
    bad_iso(iso, &fixture, 0x427, NULL, XD_GC_MALFORMED);
    write_iso(iso, &fixture, FIX_BOOT_SIZE);
    XdDisc disc = XD_DISC_INIT;
    CHECK(xd_disc_open(&disc, iso->text, XD_SOURCE_DIAGNOSTIC, XD_DISC_ISO,
                       XD_DISC_SIZE_UNSPECIFIED).code == XD_DISC_OK);
    XdGcHeader header = {0};
    expect_result(xd_gc_read_header(&disc, &header), XD_GC_OK);
    CHECK(header.fst_offset == FIX_FST);
    xd_disc_close(&disc);
    remove_fixture(iso);
    bad_iso(iso, &fixture, XD_GC_NOMINAL_SIZE - 1, NULL, XD_GC_UNSUPPORTED);
    bad_iso(iso, &fixture, XD_GC_NOMINAL_SIZE + 1, NULL, XD_GC_UNSUPPORTED);
    fixture_be32(fixture.bytes + 0x18, UINT32_C(0x5d1c9ea3));
    bad_iso(iso, &fixture, XD_GC_NOMINAL_SIZE, NULL, XD_GC_AMBIGUOUS_LAYOUT);
    fixture_be32(fixture.bytes + 0x1c, 0);
    bad_iso(iso, &fixture, XD_GC_NOMINAL_SIZE, NULL, XD_GC_UNSUPPORTED);
    fixture_be32(fixture.bytes + 0x18, 0);
    bad_iso(iso, &fixture, XD_GC_NOMINAL_SIZE, NULL, XD_GC_UNRECOGNIZED);
}

static void test_ranges(const TestPath *iso)
{
    GcFixture fixture;
    fixture_init(&fixture, "GXXP01", 0, 2);
    fixture_be32(fixture.bytes + 0x428, 11);
    bad_iso(iso, &fixture, XD_GC_NOMINAL_SIZE, NULL, XD_GC_MALFORMED);
    fixture_be32(fixture.bytes + 0x428, 12);
    fixture_be32(fixture.bytes + 0x42c, 11);
    bad_iso(iso, &fixture, XD_GC_NOMINAL_SIZE, NULL, XD_GC_MALFORMED);
    fixture_be32(fixture.bytes + 0x42c, 20);
    fixture_be32(fixture.bytes + 0x424, FIX_APP + 0x25);
    bad_iso(iso, &fixture, XD_GC_NOMINAL_SIZE, NULL, XD_GC_AMBIGUOUS_LAYOUT);
    fixture_be32(fixture.bytes + 0x424, FIX_FST);
    fixture_be32(fixture.bytes + FIX_APP + 0x14, UINT32_MAX);
    bad_iso(iso, &fixture, XD_GC_NOMINAL_SIZE, NULL, XD_GC_MALFORMED);
    fixture_be32(fixture.bytes + FIX_APP + 0x14, 16);
    fixture_be32(fixture.bytes + 0x420, (uint32_t)XD_GC_NOMINAL_SIZE - 1);
    bad_iso(iso, &fixture, XD_GC_NOMINAL_SIZE, NULL, XD_GC_MALFORMED);
    fixture_be32(fixture.bytes + 0x420, FIX_DOL);
    fixture_be32(fixture.bytes + FIX_DOL, FIX_FST - FIX_DOL);
    bad_iso(iso, &fixture, XD_GC_NOMINAL_SIZE, NULL, XD_GC_AMBIGUOUS_LAYOUT);
    fixture_be32(fixture.bytes + FIX_DOL, 0x100);
    fixture_be32(fixture.bytes + FIX_DOL + 0x90, UINT32_MAX);
    bad_iso(iso, &fixture, XD_GC_NOMINAL_SIZE, NULL, XD_GC_MALFORMED);
    fixture_be32(fixture.bytes + FIX_DOL + 0x90, 8);
    fixture_names(&fixture, 2, "f", 2);
    fixture_entry(&fixture, 1, 0, 0, FIX_DOL + 0x100, 1);
    bad_iso(iso, &fixture, XD_GC_NOMINAL_SIZE, NULL, XD_GC_AMBIGUOUS_LAYOUT);
    fixture_entry(&fixture, 1, 0, 0, (uint32_t)XD_GC_NOMINAL_SIZE - 1, 2);
    bad_iso(iso, &fixture, XD_GC_NOMINAL_SIZE, NULL, XD_GC_MALFORMED);
    fixture_entry(&fixture, 1, 0, 0, (uint32_t)XD_GC_NOMINAL_SIZE + 1, 0);
    bad_iso(iso, &fixture, XD_GC_NOMINAL_SIZE, NULL, XD_GC_MALFORMED);
}

static void test_tree_errors(const TestPath *iso)
{
    GcFixture fixture;
    fixture_init(&fixture, "GXXJ01", 0, 0);
    fixture_entry(&fixture, 0, 0, 0, 0, 1);
    bad_iso(iso, &fixture, XD_GC_NOMINAL_SIZE, NULL, XD_GC_MALFORMED);
    fixture_entry(&fixture, 0, 1, 1, 0, 1);
    bad_iso(iso, &fixture, XD_GC_NOMINAL_SIZE, NULL, XD_GC_MALFORMED);
    fixture_entry(&fixture, 0, 1, 0, 1, 1);
    bad_iso(iso, &fixture, XD_GC_NOMINAL_SIZE, NULL, XD_GC_MALFORMED);
    fixture_entry(&fixture, 0, 1, 0, 0, 0);
    bad_iso(iso, &fixture, XD_GC_NOMINAL_SIZE, NULL, XD_GC_MALFORMED);
    fixture_entry(&fixture, 0, 1, 0, 0, UINT32_MAX);
    bad_iso(iso, &fixture, XD_GC_NOMINAL_SIZE, NULL, XD_GC_MALFORMED);
    fixture_names(&fixture, 4, "branch", 7);
    fixture_entry(&fixture, 1, 1, 0, 0, 3);
    fixture_entry(&fixture, 2, 1, 0, 1, 4);
    fixture_entry(&fixture, 3, 0, 0, FIX_FILE, 1);
    bad_iso(iso, &fixture, XD_GC_NOMINAL_SIZE, NULL, XD_GC_MALFORMED);
    fixture_entry(&fixture, 2, 1, 0, 2, 3);
    bad_iso(iso, &fixture, XD_GC_NOMINAL_SIZE, NULL, XD_GC_MALFORMED);
    fixture_entry(&fixture, 2, 1, 0, 1, 2);
    bad_iso(iso, &fixture, XD_GC_NOMINAL_SIZE, NULL, XD_GC_MALFORMED);
    fixture_entry(&fixture, 2, 1, 0, 1, 3);
    fixture_entry(&fixture, 3, 0, 7, FIX_FILE, 1);
    bad_iso(iso, &fixture, XD_GC_NOMINAL_SIZE, NULL, XD_GC_MALFORMED);
    fixture_entry(&fixture, 3, 0, 0xffffff, FIX_FILE, 1);
    bad_iso(iso, &fixture, XD_GC_NOMINAL_SIZE, NULL, XD_GC_MALFORMED);
    fixture_entry(&fixture, 3, 2, 0, FIX_FILE, 1);
    bad_iso(iso, &fixture, XD_GC_NOMINAL_SIZE, NULL, XD_GC_UNSUPPORTED);
    fixture_entry(&fixture, 3, 0, 0, FIX_FILE, 1);
    fixture_names(&fixture, 4, "nonul", 5);
    bad_iso(iso, &fixture, XD_GC_NOMINAL_SIZE, NULL, XD_GC_MALFORMED);
    fixture_names(&fixture, 4, "branch", 7);
    XdFstLimits limits = XD_FST_LIMITS_DEFAULT;
    limits.entries = 3;
    bad_iso(iso, &fixture, XD_GC_NOMINAL_SIZE, &limits, XD_GC_LIMIT_EXCEEDED);
    limits.entries = 4;
    limits.table_bytes = 12;
    bad_iso(iso, &fixture, XD_GC_NOMINAL_SIZE, &limits, XD_GC_LIMIT_EXCEEDED);
    fixture_names(&fixture, 258, "d", 2);
    for (uint32_t i = 1; i < 258; ++i) {
        fixture_entry(&fixture, i, 1, 0, i - 1, 258);
    }
    bad_iso(iso, &fixture, XD_GC_NOMINAL_SIZE, NULL, XD_GC_LIMIT_EXCEEDED);
    fixture_names(&fixture, 257, "d", 2);
    for (uint32_t i = 1; i < 257; ++i) {
        fixture_entry(&fixture, i, 1, 0, i - 1, 257);
    }
    write_iso(iso, &fixture, XD_GC_NOMINAL_SIZE);
    XdGcImage image = XD_GC_IMAGE_INIT;
    expect_result(open_image(&image, iso, XD_DISC_ISO, NULL), XD_GC_OK);
    CHECK(at(&image, 256).parent_index == 255);
    xd_gc_close(&image);
    remove_fixture(iso);
}

static void test_names(const TestPath *iso)
{
    static const char *const names[] = {"", ".", "..", "foo/bar", "a\\b", "CON", "con",
                                         "x:y", "\xff\x80", "Case", "case", "Case", "Case"};
    enum { NAME_COUNT = sizeof(names) / sizeof(names[0]) };
    GcFixture fixture;
    fixture_init(&fixture, "GXXP01", 0, 2);
    unsigned char pool[256];
    size_t used = 0;
    uint32_t case_offset = 0;
    for (uint32_t i = 0; i < NAME_COUNT; ++i) {
        size_t length = strlen(names[i]) + 1;
        CHECK(used + length <= sizeof(pool));
        memcpy(pool + used, names[i], length);
        uint32_t offset = (uint32_t)used;
        if (i == 9) {
            case_offset = offset;
        } else if (i == 12) {
            offset = case_offset;
        }
        fixture_entry(&fixture, i + 1, 0, offset, FIX_FILE + i * 4, 4);
        used += length;
    }
    fixture_entry(&fixture, 2, 0, 1, FIX_FILE, 4);
    fixture_entry(&fixture, 3, 0, 3, FIX_FILE + 3, 16);
    fixture_entry(&fixture, 4, 0, 6, (uint32_t)XD_GC_NOMINAL_SIZE - 2, 2);
    fixture_entry(&fixture, 5, 0, 14, (uint32_t)XD_GC_NOMINAL_SIZE, 0);
    fixture_entry(&fixture, NAME_COUNT + 1u, 1, 1, 0, NAME_COUNT + 2u);
    fixture_entry(&fixture, NAME_COUNT + 2u, 1, case_offset + 1u, 0, NAME_COUNT + 3u);
    fixture_names(&fixture, NAME_COUNT + 3u, pool, used);
    write_iso(iso, &fixture, XD_GC_NOMINAL_SIZE);
    XdGcImage image = XD_GC_IMAGE_INIT;
    expect_result(open_image(&image, iso, XD_DISC_ISO, NULL), XD_GC_OK);
    for (uint32_t i = 0; i < NAME_COUNT; ++i) {
        XdFstEntry entry = at(&image, i + 1);
        CHECK(entry.name && entry.name_length == strlen(names[i]) &&
              memcmp(entry.name, names[i], entry.name_length) == 0);
        CHECK(entry.duplicate_name == (i == 1 || i == 9 || i == 11 || i == 12));
    }
    CHECK(at(&image, 1).range_alias && at(&image, 2).range_alias && at(&image, 1).range_overlap);
    CHECK(!at(&image, 3).range_alias && at(&image, 3).range_overlap);
    CHECK(at(&image, 4).offset + at(&image, 4).size == XD_GC_NOMINAL_SIZE);
    CHECK(at(&image, 5).offset == XD_GC_NOMINAL_SIZE && at(&image, 5).coverage == XD_FST_NO_PAYLOAD);
    XdFstEntry suffix = at(&image, NAME_COUNT + 2u);
    CHECK(suffix.name_length == 3 && memcmp(suffix.name, "ase", 3) == 0);
    CHECK(at(&image, NAME_COUNT + 1u).subtree_end == NAME_COUNT + 2u);
    xd_gc_close(&image);
    remove_fixture(iso);

    unsigned char long_name[XD_FST_MAX_NAME_SCAN + 1];
    memset(long_name, 'n', sizeof(long_name));
    long_name[sizeof(long_name) - 1] = 0;
    fixture_entry(&fixture, 1, 0, 0, FIX_FILE, 0);
    fixture_names(&fixture, 2, long_name, sizeof(long_name));
    bad_iso(iso, &fixture, XD_GC_NOMINAL_SIZE, NULL, XD_GC_LIMIT_EXCEEDED);
    long_name[sizeof(long_name) - 2] = 0;
    fixture_names(&fixture, 2, long_name, sizeof(long_name) - 1);
    write_iso(iso, &fixture, XD_GC_NOMINAL_SIZE);
    expect_result(open_image(&image, iso, XD_DISC_ISO, NULL), XD_GC_OK);
    CHECK(at(&image, 1).name_length == XD_FST_MAX_NAME_SCAN - 1u);
    xd_gc_close(&image);
    remove_fixture(iso);
}

static void test_ciso(const TestPath *path)
{
    GcFixture fixture;
    fixture_init(&fixture, "GXXP01", 0, 2);
    fixture_entry(&fixture, 1, 0, 0, FIX_BLOCK - 1, 2);
    fixture_entry(&fixture, 2, 0, 0, FIX_BLOCK + 2, 4);
    fixture_entry(&fixture, 3, 0, 0, (uint32_t)XD_GC_NOMINAL_SIZE - 1, 1);
    fixture_names(&fixture, 4, "f", 2);
    CisoLayout envelope = full_ciso;
    envelope.nkit = true;
    write_ciso(path, &fixture, envelope);
    XdGcImage image = XD_GC_IMAGE_INIT;
    expect_result(open_image(&image, path, XD_DISC_AUTO, NULL), XD_GC_OK);
    XdGcInfo info = image_info(&image);
    CHECK(info.disc.format == XD_DISC_CISO && info.disc.logical_size == XD_GC_NOMINAL_SIZE);
    CHECK(info.disc.source.size == FIX_CISO_HEADER + 2u * FIX_BLOCK + 576u);
    CHECK(info.disc.map_capacity > info.nominal_size && info.requested_ciso_size == info.nominal_size);
    CHECK(info.disc.suffix_size == 576 && info.disc.suffix == XD_DISC_SUFFIX_NKIT_INCONSISTENT &&
          info.disc.nkit.fields_available && info.disc.nkit.declared_size != info.nominal_size);
    CHECK(at(&image, 1).coverage == XD_FST_MIXED);
    CHECK(at(&image, 2).coverage == XD_FST_VIRTUAL_ZERO);
    CHECK(at(&image, 3).coverage == XD_FST_STORED);
    xd_gc_close(&image);
    remove_fixture(path);

    const CisoLayout layouts[] = {{FIX_BLOCK, true, false, false, false},
                                  {FIX_BLOCK, false, true, false, false},
                                  {FIX_BLOCK / 2, true, true, false, false},
                                  {FIX_BLOCK, true, true, true, false}};
    const XdGcCode errors[] = {XD_GC_AMBIGUOUS_LAYOUT, XD_GC_MISSING_METADATA,
                               XD_GC_UNSUPPORTED, XD_GC_DISC_ERROR};
    for (size_t i = 0; i < sizeof(layouts) / sizeof(layouts[0]); ++i) {
        write_ciso(path, &fixture, layouts[i]);
        XdGcResult result = open_image(&image, path, XD_DISC_CISO, NULL);
        expect_result(result, errors[i]);
        if (i == 3) {
            CHECK(result.disc_error.code == XD_DISC_MALFORMED);
        }
        CHECK(image.state == NULL);
        remove_fixture(path);
    }
    fixture_be32(fixture.bytes + 0x424, FIX_BLOCK - 12);
    write_ciso(path, &fixture, full_ciso);
    expect_result(open_image(&image, path, XD_DISC_CISO, NULL), XD_GC_MISSING_METADATA);
    CHECK(image.state == NULL);
    remove_fixture(path);
    fixture_be32(fixture.bytes + 0x424, FIX_FST);
    fixture_be32(fixture.bytes + FIX_DOL, FIX_BLOCK - FIX_DOL);
    write_ciso(path, &fixture, full_ciso);
    expect_result(open_image(&image, path, XD_DISC_CISO, NULL), XD_GC_MISSING_METADATA);
    CHECK(image.state == NULL);
    remove_fixture(path);
}

enum { RANDOM_CASES = 32, MODEL_CAPACITY = 256, MODEL_NAME_CAPACITY = 8 };

typedef struct ModelEntry {
    uint32_t parent;
    uint32_t end;
    uint32_t offset;
    uint32_t size;
    uint32_t name_offset;
    uint32_t name_length;
    unsigned char name[MODEL_NAME_CAPACITY + 1];
    bool directory;
} ModelEntry;

typedef struct Model {
    ModelEntry entries[MODEL_CAPACITY];
    uint32_t count;
    uint32_t directories;
    uint32_t rng;
} Model;

static uint32_t random_value(Model *model)
{
    uint32_t state = model->rng;
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    model->rng = state;
    return state;
}

static uint32_t model_add(Model *model, uint32_t parent, bool directory)
{
    CHECK(model->count < MODEL_CAPACITY);
    uint32_t index = model->count++;
    ModelEntry *entry = &model->entries[index];
    entry->parent = parent;
    entry->directory = directory;
    uint32_t variant = random_value(model) % 4;
    if (variant == 0) {
        entry->name[0] = 'x';
        entry->name_length = 1;
    } else {
        entry->name_length = random_value(model) % (MODEL_NAME_CAPACITY + 1u);
        for (uint32_t i = 0; i < entry->name_length; ++i) {
            entry->name[i] = (unsigned char)(1u + random_value(model) % 255u);
        }
    }
    if (directory) {
        ++model->directories;
    } else {
        entry->offset = FIX_FILE + random_value(model) % 64;
        entry->size = random_value(model) % 11;
    }
    return index;
}

/* Fixture generator: expected parents are explicit inputs to construction
 * and expected subtree ends are recorded on return from this bounded tree.
 */
static void model_tree(Model *model, uint32_t parent, unsigned depth)
{
    uint32_t index = model_add(model, parent, true);
    uint32_t children = random_value(model) % 5;
    for (uint32_t i = 0; i < children; ++i) {
        if (depth < 4 && random_value(model) % 3 == 0) {
            model_tree(model, index, depth + 1);
        } else {
            (void)model_add(model, index, false);
        }
    }
    model->entries[index].end = model->count;
}

static void serialize_model(Model *model, GcFixture *fixture)
{
    unsigned char names[MODEL_CAPACITY * (MODEL_NAME_CAPACITY + 1)];
    uint32_t used = 0;
    for (uint32_t index = 1; index < model->count; ++index) {
        ModelEntry *entry = &model->entries[index];
        uint32_t first = entry->directory ? entry->parent : entry->offset;
        uint32_t second = entry->directory ? entry->end : entry->size;
        entry->name_offset = used;
        fixture_entry(fixture, index, (uint8_t)entry->directory, used, first, second);
        memcpy(names + used, entry->name, entry->name_length + 1u);
        used += entry->name_length + 1u;
    }
    fixture_names(fixture, model->count, names, used);
}

static void compare_entries(XdGcImage *image, const Model *model)
{
    XdGcInfo info = image_info(image);
    CHECK(info.counts.entries == model->count && info.counts.directories == model->directories &&
          info.counts.files == model->count - model->directories);
    for (uint32_t index = 0; index < model->count; ++index) {
        const ModelEntry *expected = &model->entries[index];
        XdFstEntry actual = at(image, index);
        CHECK(actual.index == index && actual.parent_index == expected->parent &&
              actual.type == (expected->directory ? XD_FST_DIRECTORY : XD_FST_FILE) &&
              actual.subtree_end == expected->end && actual.offset == expected->offset &&
              actual.size == expected->size);
        CHECK(actual.coverage == (expected->size == 0 ? XD_FST_NO_PAYLOAD : XD_FST_STORED));
        if (index == 0) {
            CHECK(actual.name == NULL && actual.name_length == 0);
            continue;
        }
        CHECK(actual.name != NULL && actual.name_length == expected->name_length &&
              actual.name_offset == expected->name_offset &&
              memcmp(actual.name, expected->name, expected->name_length) == 0);
        /* Small quadratic oracle, independent of production's sorted groups. */
        bool duplicate = false, alias = false, overlap = false;
        for (uint32_t j = 1; j < model->count; ++j) {
            if (j == index) {
                continue;
            }
            const ModelEntry *other = &model->entries[j];
            duplicate |= other->parent == expected->parent &&
                         other->name_length == expected->name_length &&
                         memcmp(other->name, expected->name, expected->name_length) == 0;
            if (expected->size == 0 || other->size == 0) {
                continue;
            }
            if (expected->offset == other->offset && expected->size == other->size) {
                alias = true;
            } else {
                overlap |= expected->offset < other->offset + other->size &&
                           other->offset < expected->offset + expected->size;
            }
        }
        CHECK(actual.duplicate_name == duplicate && actual.range_alias == alias &&
              actual.range_overlap == overlap);
    }
}

static XdGcCode mutate_model(GcFixture *fixture, const Model *model, unsigned variant)
{
    unsigned char *first = fixture->bytes + FIX_FST + 12;
    switch (variant % 6) {
    case 0:
        /* Header's FST range can no longer contain the declared entries. */
        fixture_be32(fixture->bytes + 0x428, 12);
        return XD_GC_MALFORMED;
    case 1:
        /* A directory declaring itself as parent cannot be inside the root. */
        fixture_be32(first + 4, 1);
        return XD_GC_MALFORMED;
    case 2:
        fixture_be32(first + 8, model->count + 1);
        return XD_GC_MALFORMED;
    case 3:
        first[0] = 2;
        return XD_GC_UNSUPPORTED;
    case 4:
        /* The first name reference is beyond the encoded name area. */
        first[1] = 0xff;
        return XD_GC_MALFORMED;
    default:
        /* Revision changes edition metadata and leaves structural validity. */
        fixture->bytes[7] = 3;
        return XD_GC_OK;
    }
}

static void test_generated(const TestPath *iso, const TestPath *ciso)
{
    const uint32_t seed = UINT32_C(0x33f57209);
    uint32_t next_seed = seed, total = 0, accepted_mutations = 0;
    for (unsigned i = 0; i < RANDOM_CASES; ++i) {
        Model model = {.count = 1, .directories = 1, .rng = next_seed};
        model.entries[0].directory = true;
        model_tree(&model, 0, 1);
        (void)model_add(&model, 0, false);
        model.entries[0].end = model.count;
        total += model.count;
        next_seed = random_value(&model);
        GcFixture fixture;
        fixture_init(&fixture, "GXXE01", 0, 1);
        serialize_model(&model, &fixture);
        for (unsigned mutated = 0; mutated < 2; ++mutated) {
            XdGcCode expected = mutated ? mutate_model(&fixture, &model, i) : XD_GC_OK;
            write_iso(iso, &fixture, XD_GC_NOMINAL_SIZE);
            write_ciso(ciso, &fixture, full_ciso);
            XdGcImage flat = XD_GC_IMAGE_INIT, packed = XD_GC_IMAGE_INIT;
            expect_result(open_image(&flat, iso, XD_DISC_ISO, NULL), expected);
            expect_result(open_image(&packed, ciso, XD_DISC_CISO, NULL), expected);
            if (expected == XD_GC_OK) {
                compare_entries(&flat, &model);
                compare_entries(&packed, &model);
                if (mutated != 0) {
                    ++accepted_mutations;
                    CHECK(image_info(&flat).header.edition == XD_GC_UNSUPPORTED_REVISION);
                    CHECK(image_info(&packed).header.edition == XD_GC_UNSUPPORTED_REVISION);
                }
            } else {
                CHECK(flat.state == NULL && packed.state == NULL);
            }
            xd_gc_close(&flat);
            xd_gc_close(&packed);
            remove_fixture(iso);
            remove_fixture(ciso);
        }
    }
    printf("GameCube differential seed 0x%08lx: %u ISO/CISO tree pairs, %lu entries per backend; "
           "%u mutation pairs, %lu accepted and %lu rejected; generator depth 4, at most 4 children.\n",
           (unsigned long)seed, (unsigned)RANDOM_CASES, (unsigned long)total, (unsigned)RANDOM_CASES,
           (unsigned long)accepted_mutations, (unsigned long)(RANDOM_CASES - accepted_mutations));
}

int main(int argc, char **argv)
{
    CHECK(argc == 2);
    bool generated = strcmp(argv[1], "generated") == 0;
    CHECK(generated || strcmp(argv[1], "cases") == 0);
    TestPath iso = fixture_path(generated ? NATIVE("gc-generated.iso") : NATIVE("gc-edges.iso"));
    TestPath ciso = fixture_path(generated ? NATIVE("gc-generated.ciso") : NATIVE("gc-edges.ciso"));
    if (!sparse_probe(&iso)) {
        puts("Skipped synthetic GameCube native cases: sparse files unavailable.");
        return 77;
    }
    if (generated) {
        test_generated(&iso, &ciso);
    } else {
        test_header(&iso);
        test_ranges(&iso);
        test_tree_errors(&iso);
        test_names(&iso);
        test_ciso(&ciso);
    }
    return EXIT_SUCCESS;
}
