/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
#include "xd_source_window.h"
#include "xd_test.h"

#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <aclapi.h>
#include <sddl.h>
#include <winioctl.h>
#include <wchar.h>
#define NATIVE(text) L##text
#else
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#define NATIVE(text) text
#endif

enum { PATH_CAPACITY = 2048 };
typedef struct TestPath {
    XdSourcePath name[PATH_CAPACITY];
} TestPath;

static TestPath fixture(const XdSourcePath *name)
{
    TestPath result;
#ifdef _WIN32
    DWORD length = GetCurrentDirectoryW(PATH_CAPACITY, result.name);
    CHECK(length > 0 && (size_t)length + wcslen(name) + 2 < PATH_CAPACITY);
    result.name[length++] = L'\\';
    memcpy(result.name + length, name, (wcslen(name) + 1) * sizeof(*name));
#else
    CHECK(getcwd(result.name, sizeof(result.name)) != NULL);
    size_t length = strlen(result.name);
    CHECK(length + strlen(name) + 2 < PATH_CAPACITY);
    result.name[length++] = '/';
    memcpy(result.name + length, name, strlen(name) + 1);
#endif
    return result;
}

static void remove_fixture(const TestPath *path)
{
#ifdef _WIN32
    CHECK(DeleteFileW(path->name));
#else
    CHECK(unlink(path->name) == 0);
#endif
}

static void rename_fixture(const TestPath *old, const TestPath *new_path)
{
#ifdef _WIN32
    CHECK(MoveFileExW(old->name, new_path->name, 0));
#else
    CHECK(rename(old->name, new_path->name) == 0);
#endif
}

static void create_fixture(const TestPath *path, const unsigned char *data, size_t length)
{
#ifdef _WIN32
    HANDLE file = CreateFileW(path->name, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE |
                             FILE_SHARE_DELETE, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    CHECK(file != INVALID_HANDLE_VALUE);
    if (length > 0) {
        DWORD count = 0;
        CHECK(WriteFile(file, data, (DWORD)length, &count, NULL) && (size_t)count == length);
    }
    CHECK(CloseHandle(file));
#else
    int fd = open(path->name, O_CREAT | O_EXCL | O_WRONLY | O_CLOEXEC, 0600);
    CHECK(fd != -1);
    if (length > 0) {
        CHECK(write(fd, data, length) == (ssize_t)length);
    }
    CHECK(close(fd) == 0);
#endif
}

static bool same_identity(const XdSourceInfo *a, const XdSourceInfo *b)
{
    return a->identity.volume == b->identity.volume &&
           memcmp(a->identity.file, b->identity.file, sizeof(a->identity.file)) == 0;
}

static void test_regular(void)
{
    const unsigned char input[] = {0, 1, 2, 3, 4, 5};
#ifdef _WIN32
    TestPath file = fixture(L"io-lectura-\u00f1-\u65e5.bin");
#else
    TestPath file = fixture("io-lectura-\xc3\xb1-\xe6\x97\xa5.bin");
#endif
    TestPath other = fixture(NATIVE("io-segundo.bin"));
    TestPath missing = fixture(NATIVE("io-inexistente.bin"));
    create_fixture(&file, input, sizeof(input));
    create_fixture(&other, NULL, 0);

    XdFileSource source = XD_FILE_SOURCE_INIT;
    CHECK(xd_source_open(&source, missing.name, XD_SOURCE_DIAGNOSTIC) == XD_SOURCE_NOT_FOUND);
    xd_source_close(&source);
    CHECK(xd_source_open(&source, file.name, XD_SOURCE_DIAGNOSTIC) == XD_SOURCE_OK);
    CHECK(xd_source_open(&source, file.name, XD_SOURCE_DIAGNOSTIC) == XD_SOURCE_BAD_STATE);
    XdSourceInfo first;
    CHECK(xd_source_info(&source, &first) == XD_SOURCE_OK);
    CHECK(first.size == sizeof(input) && first.assurance == XD_SOURCE_UNVERIFIED);
    CHECK(xd_source_check(&source, true) == XD_SOURCE_UNSTABLE);
    CHECK(xd_source_check(&source, false) == XD_SOURCE_OK);

    _Alignas(uint32_t) unsigned char bytes[8] = {0};
    XdBinaryReader reader = {0};
    uint32_t value = 0;
    CHECK(xd_source_read_window(&source, 1, 4, bytes + 1, sizeof(bytes) - 1, &reader)
          == XD_SOURCE_OK);
    CHECK(xd_binary_reader_read_u32_be(&reader, &value) && value == UINT32_C(0x01020304));
    CHECK(xd_source_read_window(&source, 1, 4, bytes, sizeof(bytes), &reader) == XD_SOURCE_OK);
    CHECK(xd_binary_reader_read_u32_le(&reader, &value) && value == UINT32_C(0x04030201));

    size_t count = 0;
    CHECK(xd_source_read_some(&source, 5, 1, bytes, sizeof(bytes), &count) == XD_SOURCE_OK);
    CHECK(count == 1 && bytes[0] == 5);
    CHECK(xd_source_read_exact(&source, 0, 2, bytes, sizeof(bytes)) == XD_SOURCE_OK);
    CHECK(bytes[0] == 0 && bytes[1] == 1);
    CHECK(xd_source_read_exact(&source, 4, 2, bytes, sizeof(bytes)) == XD_SOURCE_OK);
    CHECK(bytes[0] == 4 && bytes[1] == 5);
    CHECK(xd_source_read_exact(&source, 0, 2, bytes, sizeof(bytes)) == XD_SOURCE_OK);
    CHECK(bytes[0] == 0 && bytes[1] == 1);
    CHECK(xd_source_read_some(&source, sizeof(input), 0, NULL, 0, &count) == XD_SOURCE_OK);
    CHECK(count == 0);
    CHECK(xd_source_read_exact(&source, sizeof(input), 1, bytes, sizeof(bytes))
          == XD_SOURCE_OUT_OF_RANGE);
    CHECK(xd_source_read_exact(&source, sizeof(input) + 1u, 0, NULL, 0)
          == XD_SOURCE_OUT_OF_RANGE);
    xd_source_close(&source);
    xd_source_close(&source);

    CHECK(xd_source_open(&source, file.name, XD_SOURCE_DIAGNOSTIC) == XD_SOURCE_OK);
    XdSourceInfo reopened;
    CHECK(xd_source_info(&source, &reopened) == XD_SOURCE_OK && same_identity(&first, &reopened));
    xd_source_close(&source);
    CHECK(xd_source_open(&source, other.name, XD_SOURCE_DIAGNOSTIC) == XD_SOURCE_OK);
    XdSourceInfo empty;
    CHECK(xd_source_info(&source, &empty) == XD_SOURCE_OK);
    CHECK(empty.size == 0 && !same_identity(&first, &empty));
    CHECK(xd_source_read_window(&source, 0, 0, NULL, 0, &reader) == XD_SOURCE_OK);
    CHECK(reader.initialized && reader.size == 0);
    CHECK(xd_source_read_exact(&source, 0, 1, bytes, sizeof(bytes)) == XD_SOURCE_OUT_OF_RANGE);
    xd_source_close(&source);
    remove_fixture(&file);
    remove_fixture(&other);
}

static void resize_fixture(const TestPath *file, int size)
{
#ifdef _WIN32
    HANDLE writer = CreateFileW(file->name, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE |
                               FILE_SHARE_DELETE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    CHECK(writer != INVALID_HANDLE_VALUE);
    LARGE_INTEGER offset;
    offset.QuadPart = size;
    CHECK(SetFilePointerEx(writer, offset, NULL, FILE_BEGIN) && SetEndOfFile(writer));
    CHECK(CloseHandle(writer));
#else
    CHECK(truncate(file->name, (off_t)size) == 0);
#endif
}

typedef enum ModificationTimes {
    FORCE_OBSERVABLE_TIME,
    LEAVE_TIMES_TO_FILESYSTEM,
    RESTORE_ACCESS_AND_WRITE_TIMES
} ModificationTimes;

static void replace_data(const TestPath *file, ModificationTimes times)
{
    const unsigned char change = 0xff;
#ifdef _WIN32
    HANDLE writer = CreateFileW(file->name, GENERIC_READ | GENERIC_WRITE,
                               FILE_SHARE_READ | FILE_SHARE_WRITE |
                               FILE_SHARE_DELETE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    CHECK(writer != INVALID_HANDLE_VALUE);
    FILETIME access = {0};
    FILETIME modified = {0};
    if (times == RESTORE_ACCESS_AND_WRITE_TIMES) {
        CHECK(GetFileTime(writer, NULL, &access, &modified));
    }
    DWORD written = 0;
    CHECK(WriteFile(writer, &change, 1, &written, NULL) && written == 1);
    if (times == FORCE_OBSERVABLE_TIME) {
        FILETIME now;
        GetSystemTimeAsFileTime(&now);
        /* Make the modification observable even on a clock with coarse resolution. */
        ULARGE_INTEGER later = {.LowPart = now.dwLowDateTime, .HighPart = now.dwHighDateTime};
        later.QuadPart += UINT64_C(10000000);
        FILETIME new_time = {.dwLowDateTime = later.LowPart, .dwHighDateTime = later.HighPart};
        CHECK(SetFileTime(writer, NULL, NULL, &new_time));
    } else if (times == RESTORE_ACCESS_AND_WRITE_TIMES) {
        CHECK(SetFileTime(writer, NULL, &access, &modified));
    }
    CHECK(CloseHandle(writer));
#else
    int fd = open(file->name, O_WRONLY | O_CLOEXEC);
    CHECK(fd != -1);
    struct stat saved = {0};
    if (times == RESTORE_ACCESS_AND_WRITE_TIMES) {
        CHECK(fstat(fd, &saved) == 0);
    }
    CHECK(pwrite(fd, &change, 1, 0) == 1);
    if (times == FORCE_OBSERVABLE_TIME) {
        const struct timespec observable[] = {{.tv_nsec = UTIME_OMIT}, {.tv_sec = 2}};
        CHECK(futimens(fd, observable) == 0);
    } else if (times == RESTORE_ACCESS_AND_WRITE_TIMES) {
        const struct timespec restored[] = {saved.st_atim, saved.st_mtim};
        CHECK(futimens(fd, restored) == 0);
    }
    CHECK(close(fd) == 0);
#endif
}

static void test_change(void)
{
    const unsigned char input[] = {1, 2, 3};
    TestPath file = fixture(NATIVE("io-cambio.bin"));
    TestPath moved = fixture(NATIVE("io-renombrado.bin"));
    for (unsigned int scenario = 0; scenario < 5; ++scenario) {
        create_fixture(&file, input, sizeof(input));
        XdFileSource source = XD_FILE_SOURCE_INIT;
        CHECK(xd_source_open(&source, file.name, XD_SOURCE_DIAGNOSTIC) == XD_SOURCE_OK);
        if (scenario < 2) {
            resize_fixture(&file, scenario == 0 ? 1 : 7);
        } else if (scenario == 2) {
            replace_data(&file, FORCE_OBSERVABLE_TIME);
        } else if (scenario == 3) {
            rename_fixture(&file, &moved);
            create_fixture(&file, input, sizeof(input));
        } else {
            remove_fixture(&file);
        }
        unsigned char dest = 0xaa;
        CHECK(xd_source_read_exact(&source, 0, 1, &dest, 1) == XD_SOURCE_CHANGED);
        CHECK(dest == 0xaa);
        CHECK(xd_source_check(&source, false) == XD_SOURCE_CHANGED);
        CHECK(xd_source_open(&source, file.name, XD_SOURCE_DIAGNOSTIC) == XD_SOURCE_BAD_STATE);
        xd_source_close(&source);
        if (scenario != 4) {
            remove_fixture(&file);
        }
        if (scenario == 3) {
            remove_fixture(&moved);
        }
    }
}

static void test_diagnostic_same_size(ModificationTimes times)
{
    const unsigned char input[] = {1, 2, 3};
    TestPath file = fixture(NATIVE("io-diagnostico.bin"));
    create_fixture(&file, input, sizeof(input));
    XdFileSource source = XD_FILE_SOURCE_INIT;
    CHECK(xd_source_open(&source, file.name, XD_SOURCE_DIAGNOSTIC) == XD_SOURCE_OK);
    XdSourceInfo info;
    CHECK(xd_source_info(&source, &info) == XD_SOURCE_OK && info.assurance == XD_SOURCE_UNVERIFIED);
    replace_data(&file, times);
    unsigned char dest = 0xaa;
    XdSourceResult outcome = xd_source_read_exact(&source, 0, 1, &dest, 1);
    const char *scenario = times == RESTORE_ACCESS_AND_WRITE_TIMES
                               ? "access and write times restored" : "filesystem times unforced";
    if (outcome == XD_SOURCE_CHANGED) {
        CHECK(dest == 0xaa);
        CHECK(xd_source_info(&source, &info) == XD_SOURCE_CHANGED);
        CHECK(xd_source_check(&source, true) == XD_SOURCE_CHANGED);
        printf("Diagnostic observation (%s): detected\n", scenario);
    } else {
        CHECK(outcome == XD_SOURCE_OK && dest == 0xff);
        CHECK(xd_source_info(&source, &info) == XD_SOURCE_OK && info.assurance == XD_SOURCE_UNVERIFIED);
        CHECK(xd_source_check(&source, true) == XD_SOURCE_UNSTABLE);
        printf("Diagnostic observation (%s): not detected, still unverified\n", scenario);
    }
    xd_source_close(&source);
    remove_fixture(&file);
}

static int test_sparse(void)
{
    const uint64_t offsets[] = {
        UINT64_C(0x7fffffff), UINT64_C(0x80000000), UINT64_C(0xffffffff),
        UINT64_C(0x100000000), UINT64_C(0x100000100)
    };
    TestPath file = fixture(NATIVE("io-disperso.bin"));
#ifdef _WIN32
    HANDLE writer = CreateFileW(file.name, GENERIC_READ | GENERIC_WRITE, 0, NULL, CREATE_NEW,
                               FILE_ATTRIBUTE_NORMAL, NULL);
    CHECK(writer != INVALID_HANDLE_VALUE);
    DWORD count = 0;
    if (!DeviceIoControl(writer, FSCTL_SET_SPARSE, NULL, 0, NULL, 0, &count, NULL)) {
        DWORD error = GetLastError();
        CHECK(CloseHandle(writer));
        remove_fixture(&file);
        if (error == ERROR_INVALID_FUNCTION || error == ERROR_NOT_SUPPORTED) {
            return 77;
        }
        CHECK(false);
    }
    for (size_t i = 0; i < sizeof(offsets) / sizeof(offsets[0]); ++i) {
        LARGE_INTEGER offset;
        offset.QuadPart = (LONGLONG)offsets[i];
        unsigned char byte = (unsigned char)(i + 1);
        CHECK(SetFilePointerEx(writer, offset, NULL, FILE_BEGIN));
        CHECK(WriteFile(writer, &byte, 1, &count, NULL) && count == 1);
    }
    CHECK(CloseHandle(writer));
    SetLastError(ERROR_SUCCESS);
    DWORD high = 0;
    DWORD low = GetCompressedFileSizeW(file.name, &high);
    CHECK(low != INVALID_FILE_SIZE || GetLastError() == ERROR_SUCCESS);
    uint64_t allocated = (uint64_t)high << 32 | low;
#else
    int writer = open(file.name, O_CREAT | O_EXCL | O_RDWR | O_CLOEXEC, 0600);
    CHECK(writer != -1);
    /* Only write positions after a small probe confirms this filesystem
     * implements sparse allocation.
     */
    CHECK(ftruncate(writer, 1024 * 1024) == 0);
    struct stat stats;
    CHECK(fstat(writer, &stats) == 0 && stats.st_blocks >= 0);
    if ((uint64_t)stats.st_blocks > UINT64_C(128)) {
        CHECK(close(writer) == 0);
        remove_fixture(&file);
        return 77;
    }
    for (size_t i = 0; i < sizeof(offsets) / sizeof(offsets[0]); ++i) {
        unsigned char byte = (unsigned char)(i + 1);
        CHECK(pwrite(writer, &byte, 1, (off_t)offsets[i]) == 1);
    }
    CHECK(fstat(writer, &stats) == 0 && stats.st_blocks >= 0);
    uint64_t allocated = (uint64_t)stats.st_blocks * UINT64_C(512);
    CHECK(close(writer) == 0);
#endif
    CHECK(allocated <= UINT64_C(1048576));
    printf("Sparse physical bytes: %llu\n", (unsigned long long)allocated);
    XdFileSource source = XD_FILE_SOURCE_INIT;
    CHECK(xd_source_open(&source, file.name, XD_SOURCE_DIAGNOSTIC) == XD_SOURCE_OK);
    XdSourceInfo info;
    CHECK(xd_source_info(&source, &info) == XD_SOURCE_OK);
    CHECK(info.size == offsets[4] + 1);
    for (size_t i = 0; i < sizeof(offsets) / sizeof(offsets[0]); ++i) {
        unsigned char byte = 0;
        CHECK(xd_source_read_exact(&source, offsets[i], 1, &byte, 1) == XD_SOURCE_OK);
        CHECK(byte == (unsigned char)(i + 1));
    }
    xd_source_close(&source);
    remove_fixture(&file);
    return EXIT_SUCCESS;
}

#ifdef _WIN32
static void test_windows_permissions(void)
{
    TestPath file = fixture(L"io-acl.bin");
    create_fixture(&file, NULL, 0);
    PACL original = NULL;
    PSECURITY_DESCRIPTOR saved = NULL;
    CHECK(GetNamedSecurityInfoW(file.name, SE_FILE_OBJECT, DACL_SECURITY_INFORMATION,
                               NULL, NULL, &original, NULL, &saved) == ERROR_SUCCESS);
    SECURITY_DESCRIPTOR_CONTROL control;
    DWORD revision;
    CHECK(GetSecurityDescriptorControl(saved, &control, &revision));
    PSECURITY_DESCRIPTOR descriptor = NULL;
    CHECK(ConvertStringSecurityDescriptorToSecurityDescriptorW(
        L"D:(D;;0x1;;;WD)(A;;FA;;;WD)", SDDL_REVISION_1, &descriptor, NULL));
    BOOL present;
    BOOL defaulted;
    PACL denied = NULL;
    CHECK(GetSecurityDescriptorDacl(descriptor, &present, &denied, &defaulted));
    CHECK(present && denied != NULL);
    CHECK(SetNamedSecurityInfoW(file.name, SE_FILE_OBJECT,
                               DACL_SECURITY_INFORMATION | PROTECTED_DACL_SECURITY_INFORMATION,
                               NULL, NULL, denied, NULL) == ERROR_SUCCESS);
    XdFileSource source = XD_FILE_SOURCE_INIT;
    XdSourceResult result = xd_source_open(&source, file.name, XD_SOURCE_DIAGNOSTIC);
    xd_source_close(&source);
    SECURITY_INFORMATION protection = (control & SE_DACL_PROTECTED) != 0
        ? PROTECTED_DACL_SECURITY_INFORMATION : UNPROTECTED_DACL_SECURITY_INFORMATION;
    CHECK(SetNamedSecurityInfoW(file.name, SE_FILE_OBJECT, DACL_SECURITY_INFORMATION | protection,
                               NULL, NULL, original, NULL) == ERROR_SUCCESS);
    (void)LocalFree(descriptor);
    (void)LocalFree(saved);
    remove_fixture(&file);
    CHECK(result == XD_SOURCE_ACCESS_DENIED);
}

static int test_windows_stable(void)
{
    const unsigned char data[] = {1, 3, 5, 7};
    TestPath file = fixture(L"io-share.bin");
    TestPath moved = fixture(L"io-share-renamed.bin");
    create_fixture(&file, data, sizeof(data));
    wchar_t root[] = {file.name[0], L':', L'\\', L'\0'};
    wchar_t fs[16];
    if (GetDriveTypeW(root) != DRIVE_FIXED ||
        !GetVolumeInformationW(root, NULL, 0, NULL, NULL, NULL, fs, 16) ||
        wcscmp(fs, L"NTFS") != 0) {
        remove_fixture(&file);
        return 77;
    }
    XdFileSource source = XD_FILE_SOURCE_INIT;
    CHECK(xd_source_open(&source, file.name, XD_SOURCE_REQUIRE_STABLE) == XD_SOURCE_OK);
    XdSourceInfo info;
    CHECK(xd_source_info(&source, &info) == XD_SOURCE_OK);
    CHECK(info.assurance == XD_SOURCE_WINDOWS_SHARED_READ_ONLY);
    HANDLE writer = CreateFileW(file.name, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE |
                               FILE_SHARE_DELETE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    CHECK(writer == INVALID_HANDLE_VALUE && GetLastError() == ERROR_SHARING_VIOLATION);
    CHECK(!MoveFileExW(file.name, moved.name, 0));
    CHECK(GetLastError() == ERROR_SHARING_VIOLATION || GetLastError() == ERROR_ACCESS_DENIED);
    CHECK(xd_source_check(&source, true) == XD_SOURCE_OK);
    xd_source_close(&source);

    writer = CreateFileW(file.name, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE |
                        FILE_SHARE_DELETE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    CHECK(writer != INVALID_HANDLE_VALUE);
    CHECK(xd_source_open(&source, file.name, XD_SOURCE_REQUIRE_STABLE) == XD_SOURCE_UNSTABLE);
    HANDLE mapping = CreateFileMappingW(writer, NULL, PAGE_READWRITE, 0, 0, NULL);
    CHECK(mapping != NULL);
    void *view = MapViewOfFile(mapping, FILE_MAP_WRITE, 0, 0, 0);
    CHECK(view != NULL);
    CHECK(CloseHandle(mapping));
    CHECK(CloseHandle(writer));
    CHECK(xd_source_open(&source, file.name, XD_SOURCE_REQUIRE_STABLE) == XD_SOURCE_UNSTABLE);
    CHECK(UnmapViewOfFile(view));
    CHECK(xd_source_open(&source, file.name, XD_SOURCE_REQUIRE_STABLE) == XD_SOURCE_OK);
    unsigned char bytes[4] = {0};
    CHECK(xd_source_read_exact(&source, 0, sizeof(bytes), bytes, sizeof(bytes)) == XD_SOURCE_OK);
    CHECK(memcmp(data, bytes, sizeof(data)) == 0 && xd_source_check(&source, true) == XD_SOURCE_OK);
    xd_source_close(&source);
    remove_fixture(&file);
    return EXIT_SUCCESS;
}
#endif

int main(int argc, char **argv)
{
    if (argc == 2 && strcmp(argv[1], "sparse") == 0) {
        return test_sparse();
    }
#ifdef _WIN32
    if (argc == 2 && strcmp(argv[1], "share") == 0) {
        return test_windows_stable();
    }
    if (argc == 2 && strcmp(argv[1], "permissions") == 0) {
        test_windows_permissions();
        return EXIT_SUCCESS;
    }
#endif
    CHECK(argc == 1);
    test_regular();
    test_change();
    test_diagnostic_same_size(LEAVE_TIMES_TO_FILESYSTEM);
    test_diagnostic_same_size(RESTORE_ACCESS_AND_WRITE_TIMES);
    return EXIT_SUCCESS;
}
