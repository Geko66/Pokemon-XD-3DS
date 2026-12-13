/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
#include "fsys_fixture.h"
#include "xd_fsys.h"
#include "xd_gamecube.h"
#include "xd_test.h"

#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <io.h>
#else
#include <sys/stat.h>
#include <unistd.h>
#endif

typedef struct SyntheticFile {
    FILE *stream;
    XdSourcePath path[2048];
} SyntheticFile;

static void create_fixture(SyntheticFile *file)
{
#ifdef _WIN32
    wchar_t current[MAX_PATH];
    DWORD length = GetCurrentDirectoryW(MAX_PATH, current);
    CHECK(length > 0 && length < MAX_PATH);
    CHECK(GetTempFileNameW(current, L"xfs", 0, file->path) != 0);
    CHECK(_wfopen_s(&file->stream, file->path, L"w+b") == 0);
#else
    CHECK(getcwd(file->path, sizeof(file->path)) != NULL);
    const char suffix[] = "/xd-fsys.XXXXXX";
    size_t length = strlen(file->path);
    CHECK(length + sizeof(suffix) <= sizeof(file->path));
    memcpy(file->path + length, suffix, sizeof(suffix));
    int fd = mkstemp(file->path);
    CHECK(fd >= 0);
    file->stream = fdopen(fd, "w+b");
    CHECK(file->stream != NULL);
#endif
}

static void close_fixture(SyntheticFile *file)
{
    CHECK(fclose(file->stream) == 0);
    file->stream = NULL;
}

static void remove_fixture(SyntheticFile *file)
{
    if (file->stream != NULL) {
        close_fixture(file);
    }
#ifdef _WIN32
    CHECK(DeleteFileW(file->path));
#else
    CHECK(unlink(file->path) == 0);
#endif
}

static void write_at(SyntheticFile *file, uint64_t position, const void *bytes, size_t count)
{
    CHECK(position <= INT64_MAX);
#ifdef _WIN32
    CHECK(_fseeki64(file->stream, (int64_t)position, SEEK_SET) == 0);
#else
    CHECK(fseeko(file->stream, (off_t)position, SEEK_SET) == 0);
#endif
    CHECK(fwrite(bytes, 1, count, file->stream) == count);
}

static void extend_fixture(SyntheticFile *file, uint64_t size)
{
    const unsigned char zero = 0;
    write_at(file, size - 1, &zero, 1);
}

static bool make_sparse(SyntheticFile *file)
{
#ifdef _WIN32
    DWORD returned = 0;
    HANDLE handle = (HANDLE)_get_osfhandle(_fileno(file->stream));
    if (!DeviceIoControl(handle, FSCTL_SET_SPARSE, NULL, 0, NULL, 0, &returned, NULL)) {
        DWORD error = GetLastError();
        CHECK(error == ERROR_NOT_SUPPORTED || error == ERROR_INVALID_FUNCTION);
        return false;
    }
    return true;
#else
    extend_fixture(file, UINT64_C(1048576));
    CHECK(fflush(file->stream) == 0);
    struct stat status;
    CHECK(fstat(fileno(file->stream), &status) == 0 && status.st_blocks >= 0);
    return (uint64_t)status.st_blocks * 512u < UINT64_C(131072);
#endif
}

static void open_disc(XdDisc *disc, const SyntheticFile *file, XdDiscFormat backend, uint64_t size)
{
    CHECK(xd_disc_open(disc, file->path, XD_SOURCE_DIAGNOSTIC, backend, size).code == XD_DISC_OK);
}

static void verify_fsys(XdDisc *disc, uint64_t offset, uint64_t size)
{
    XdFsys fsys = XD_FSYS_INIT;
    XdFsysInfo info;
    XdFsysMember packed;
    CHECK(xd_fsys_open(&fsys, disc, offset, size, NULL).code == XD_FSYS_OK);
    CHECK(xd_fsys_info(&fsys, &info).code == XD_FSYS_OK &&
          info.disc_offset == offset && info.declared_size == size && info.member_count == FS_MEMBERS);
    CHECK(xd_fsys_member(&fsys, 0, &packed).code == XD_FSYS_OK &&
          packed.compression == XD_FSYS_LZSS && packed.coverage == XD_FSYS_STORED &&
          packed.disc_offset == offset + FS_LZSS && packed.alternate_name.length == 7);
    xd_fsys_close(&fsys);
}

static void verify_fst(SyntheticFile *file, XdDiscFormat backend, uint32_t expected_offset)
{
    XdGcImage gc = XD_GC_IMAGE_INIT;
    XdFstEntry entry;
    CHECK(xd_gc_open(&gc, file->path, XD_SOURCE_DIAGNOSTIC, backend, NULL).code == XD_GC_OK);
    CHECK(xd_gc_entry(&gc, 1, &entry).code == XD_GC_OK && entry.type == XD_FST_FILE &&
          entry.offset == expected_offset && entry.size == FS_SIZE && entry.coverage == XD_FST_STORED);
    CHECK(entry.name_length == 11 && memcmp(entry.name, "sample.fsys", 11) == 0);
    xd_gc_close(&gc);
    XdDisc disc = XD_DISC_INIT;
    uint64_t length = backend == XD_DISC_CISO ? XD_GC_NOMINAL_SIZE : XD_DISC_SIZE_UNSPECIFIED;
    open_disc(&disc, file, backend, length);
    verify_fsys(&disc, entry.offset, entry.size);
    xd_disc_close(&disc);
}

static int gamecube_fixtures(void)
{
    const uint32_t offset = FIX_BLOCK - 0x39;
    GcFixture gc_fixture;
    FsysFixture fsys_fixture;
    fixture_init(&gc_fixture, "XTSTZZ", 0, 0);
    fixture_entry(&gc_fixture, 1, 0, 0, offset, FS_SIZE);
    fixture_names(&gc_fixture, 2, "sample.fsys", sizeof("sample.fsys"));
    fs_fixture_init(&fsys_fixture);

    SyntheticFile file;
    create_fixture(&file);
    unsigned char header[FIX_CISO_HEADER] = {0};
    memcpy(header, "CISO", 4);
    fixture_le32(header + 4, FIX_BLOCK);
    header[8] = header[9] = header[8 + FIX_CISO_LAST] = 1;
    write_at(&file, 0, header, sizeof(header));
    write_at(&file, sizeof(header), gc_fixture.bytes, sizeof(gc_fixture.bytes));
    write_at(&file, sizeof(header) + offset, fsys_fixture.bytes, sizeof(fsys_fixture.bytes));
    extend_fixture(&file, sizeof(header) + 3u * FIX_BLOCK);
    close_fixture(&file);
    verify_fst(&file, XD_DISC_CISO, offset);
    remove_fixture(&file);
    puts("GameCube/FST with CISO FSYS header crossing adjacent stored blocks");

    create_fixture(&file);
    if (!make_sparse(&file)) {
        remove_fixture(&file);
        puts("GameCube/FST ISO skipped: filesystem does not support sparse fixtures");
        return 77;
    }
    write_at(&file, 0, gc_fixture.bytes, sizeof(gc_fixture.bytes));
    write_at(&file, offset, fsys_fixture.bytes, sizeof(fsys_fixture.bytes));
    extend_fixture(&file, XD_GC_NOMINAL_SIZE);
    close_fixture(&file);
    verify_fst(&file, XD_DISC_ISO, offset);
    remove_fixture(&file);
    puts("GameCube/FST with conventional-size sparse ISO");
    return EXIT_SUCCESS;
}

enum {
    SMALL_BLOCK = 64,
    SMALL_BASE = 43,
    SMALL_BLOCKS = (SMALL_BASE + FS_SIZE + SMALL_BLOCK - 1) / SMALL_BLOCK,
    HOLE_BLOCK = 29,
    HOLE_START = HOLE_BLOCK * SMALL_BLOCK - SMALL_BASE
};

static void write_small_ciso(SyntheticFile *file, const FsysFixture *fixture, unsigned int omit)
{
    unsigned char header[FIX_CISO_HEADER] = {0};
    unsigned char logical[SMALL_BLOCKS * SMALL_BLOCK] = {0};
    memcpy(logical + SMALL_BASE, fixture->bytes, sizeof(fixture->bytes));
    memcpy(header, "CISO", 4);
    fixture_le32(header + 4, SMALL_BLOCK);
    uint64_t physical = FIX_CISO_HEADER;
    for (unsigned int index = 0; index < SMALL_BLOCKS; ++index) {
        if (index != omit) {
            header[8 + index] = 1;
            write_at(file, physical, logical + index * SMALL_BLOCK, SMALL_BLOCK);
            physical += SMALL_BLOCK;
        }
    }
    write_at(file, 0, header, sizeof(header));
    close_fixture(file);
}

static void verify_missing(FsysFixture *fixture, unsigned int omit)
{
    SyntheticFile file;
    create_fixture(&file);
    write_small_ciso(&file, fixture, omit);
    XdDisc disc = XD_DISC_INIT;
    XdFsys fsys = XD_FSYS_INIT;
    open_disc(&disc, &file, XD_DISC_CISO, SMALL_BASE + FS_SIZE);
    CHECK(xd_fsys_open(&fsys, &disc, SMALL_BASE, FS_SIZE, NULL).code == XD_FSYS_MISSING_METADATA);
    CHECK(fsys.state == NULL);
    xd_disc_close(&disc);
    remove_fixture(&file);
}

static void ciso_coverage(void)
{
    FsysFixture fixture;
    fs_fixture_init(&fixture);
    verify_missing(&fixture, 1);
    verify_missing(&fixture, (SMALL_BASE + FS_SIZE - 1) / SMALL_BLOCK);
    uint32_t start = HOLE_START - 4;
    fs_member_extent(fixture.bytes + fs_descriptor[1], start, 9, 9);
    fs_member_extent(fixture.bytes + fs_descriptor[3], HOLE_START + 20, 6, 8);
    fixture_be32(fixture.bytes + fs_descriptor[3] + 0x0c, 0x80000000u);
    SyntheticFile file;
    create_fixture(&file);
    write_small_ciso(&file, &fixture, HOLE_BLOCK);
    XdDisc disc = XD_DISC_INIT;
    XdFsys fsys = XD_FSYS_INIT;
    open_disc(&disc, &file, XD_DISC_CISO, SMALL_BASE + FS_SIZE);
    CHECK(xd_fsys_open(&fsys, &disc, SMALL_BASE, FS_SIZE, NULL).code == XD_FSYS_OK);
    XdFsysMember member;
    CHECK(xd_fsys_member(&fsys, 1, &member).code == XD_FSYS_OK &&
          member.coverage == XD_FSYS_MIXED && member.prefix_sampled &&
          member.compression == XD_FSYS_UNCOMPRESSED);
    CHECK(xd_fsys_member(&fsys, 3, &member).code == XD_FSYS_OK &&
          member.coverage == XD_FSYS_VIRTUAL_ZERO && !member.prefix_sampled &&
          member.compression == XD_FSYS_UNKNOWN_COMPRESSION);
    xd_fsys_close(&fsys);
    xd_disc_close(&disc);
    remove_fixture(&file);

    fs_member_extent(fixture.bytes + fs_descriptor[1], start, 16, 5);
    fixture_be32(fixture.bytes + fs_descriptor[1] + 0x0c, 0x80000000u);
    memcpy(fixture.bytes + start, "LZSS", 4);
    verify_missing(&fixture, HOLE_BLOCK);
    puts("CISO mixed coverage, virtual prefix, virtual required metadata and stored LZSS signature");
}

static int high_offset(void)
{
    const uint64_t offset = UINT64_C(0x10000003b);
    SyntheticFile file;
    FsysFixture fixture;
    create_fixture(&file);
    if (!make_sparse(&file)) {
        remove_fixture(&file);
        puts("High logical offset skipped: filesystem does not support sparse fixtures");
        return 77;
    }
    fs_fixture_init(&fixture);
    write_at(&file, offset, fixture.bytes, sizeof(fixture.bytes));
    close_fixture(&file);
    XdDisc disc = XD_DISC_INIT;
    open_disc(&disc, &file, XD_DISC_ISO, XD_DISC_SIZE_UNSPECIFIED);
    verify_fsys(&disc, offset, FS_SIZE);
    xd_disc_close(&disc);
    remove_fixture(&file);
    puts("Generic flat ISO with FSYS fully above 4 GiB");
    return EXIT_SUCCESS;
}

int main(int argc, char **argv)
{
    CHECK(argc == 2);
    if (strcmp(argv[1], "fst") == 0) {
        return gamecube_fixtures();
    }
    if (strcmp(argv[1], "sparse") == 0) {
        return high_offset();
    }
    CHECK(strcmp(argv[1], "ciso") == 0);
    ciso_coverage();
    return EXIT_SUCCESS;
}
