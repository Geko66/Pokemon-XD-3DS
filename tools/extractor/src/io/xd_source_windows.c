/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
#include "xd_source_native.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

enum { WINDOWS_PATH_LIMIT = 32768, VOLUME_NAME_LIMIT = 64 };

typedef struct FileSnapshot {
    FILE_ID_INFO id;
    FILE_STANDARD_INFO standard;
    FILE_BASIC_INFO basic;
} FileSnapshot;

struct XdNativeSource {
    HANDLE handle;
    HANDLE event;
    wchar_t *path;
    FileSnapshot initial;
};

static XdSourceResult open_error(DWORD error, XdSourceProfile profile)
{
    switch (error) {
    case ERROR_FILE_NOT_FOUND:
    case ERROR_PATH_NOT_FOUND:
    case ERROR_INVALID_DRIVE:
        return XD_SOURCE_NOT_FOUND;
    case ERROR_ACCESS_DENIED:
        return XD_SOURCE_ACCESS_DENIED;
    case ERROR_SHARING_VIOLATION:
    case ERROR_USER_MAPPED_FILE:
        return profile == XD_SOURCE_REQUIRE_STABLE ? XD_SOURCE_UNSTABLE : XD_SOURCE_READ_IO;
    case ERROR_NOT_ENOUGH_MEMORY:
    case ERROR_OUTOFMEMORY:
        return XD_SOURCE_OUT_OF_MEMORY;
    default:
        return XD_SOURCE_READ_IO;
    }
}

static bool drive_path(const wchar_t *path)
{
    return ((path[0] >= L'A' && path[0] <= L'Z') ||
            (path[0] >= L'a' && path[0] <= L'z')) &&
           path[1] == L':' && path[2] == L'\\';
}

static XdSourceResult absolute_path(const wchar_t *path, wchar_t **out)
{
    const wchar_t prefix[] = L"\\\\?\\";
    const bool extended = wcsncmp(path, prefix, 4) == 0;
    const wchar_t *drive = extended ? path + 4 : path;
    if (!drive_path(drive) || drive[3] == L'\0' || wcschr(drive + 3, L':') != NULL) {
        return XD_SOURCE_INVALID_ARGUMENT;
    }
    DWORD required = GetFullPathNameW(path, 0, NULL, NULL);
    if (required == 0) {
        return open_error(GetLastError(), XD_SOURCE_DIAGNOSTIC);
    }
    const size_t extra = extended ? 0u : 4u;
    if ((size_t)required > WINDOWS_PATH_LIMIT - extra) {
        return XD_SOURCE_LIMIT_EXCEEDED;
    }

    wchar_t *normalized = malloc(((size_t)required + extra) * sizeof(*normalized));
    if (normalized == NULL) {
        return XD_SOURCE_OUT_OF_MEMORY;
    }
    if (!extended) {
        memcpy(normalized, prefix, extra * sizeof(*normalized));
    }
    DWORD written = GetFullPathNameW(path, required, normalized + extra, NULL);
    if (written == 0 || written >= required || !drive_path(normalized + 4) ||
        normalized[7] == L'\0' || wcschr(normalized + 7, L':') != NULL) {
        free(normalized);
        return XD_SOURCE_INVALID_ARGUMENT;
    }
    *out = normalized;
    return XD_SOURCE_OK;
}

static bool file_identity(HANDLE handle, FILE_ID_INFO *id)
{
    FILE_ATTRIBUTE_TAG_INFO tag;
    return GetFileType(handle) == FILE_TYPE_DISK &&
           GetFileInformationByHandleEx(handle, FileAttributeTagInfo, &tag, sizeof(tag)) &&
           (tag.FileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) == 0 &&
           GetFileInformationByHandleEx(handle, FileIdInfo, id, sizeof(*id));
}

static bool snapshot(HANDLE handle, FileSnapshot *snap)
{
    return file_identity(handle, &snap->id) &&
           GetFileInformationByHandleEx(handle, FileStandardInfo, &snap->standard,
                                        sizeof(snap->standard)) &&
           GetFileInformationByHandleEx(handle, FileBasicInfo, &snap->basic, sizeof(snap->basic)) &&
           snap->standard.EndOfFile.QuadPart >= 0;
}

static bool same_id(const FILE_ID_INFO *a, const FILE_ID_INFO *b)
{
    return a->VolumeSerialNumber == b->VolumeSerialNumber &&
           memcmp(a->FileId.Identifier, b->FileId.Identifier, sizeof(a->FileId.Identifier)) == 0;
}

static bool same_snapshot(const FileSnapshot *a, const FileSnapshot *b)
{
    return same_id(&a->id, &b->id) &&
           a->standard.EndOfFile.QuadPart == b->standard.EndOfFile.QuadPart &&
           a->basic.LastWriteTime.QuadPart == b->basic.LastWriteTime.QuadPart &&
           a->basic.ChangeTime.QuadPart == b->basic.ChangeTime.QuadPart;
}

static bool local_ntfs(const XdNativeSource *native)
{
    wchar_t root[] = {native->path[4], L':', L'\\', L'\0'};
    wchar_t fs[VOLUME_NAME_LIMIT];
    wchar_t volume[VOLUME_NAME_LIMIT];
    if (GetDriveTypeW(root) != DRIVE_FIXED ||
        !GetVolumeNameForVolumeMountPointW(root, volume, VOLUME_NAME_LIMIT) ||
        !GetVolumeInformationByHandleW(native->handle, NULL, 0, NULL, NULL, NULL,
                                      fs, VOLUME_NAME_LIMIT) ||
        CompareStringOrdinal(fs, -1, L"NTFS", -1, TRUE) != CSTR_EQUAL) {
        return false;
    }

    DWORD flags = FILE_NAME_OPENED | VOLUME_NAME_GUID;
    DWORD needed = GetFinalPathNameByHandleW(native->handle, NULL, 0, flags);
    if (needed == 0 || needed > WINDOWS_PATH_LIMIT) {
        return false;
    }
    wchar_t *actual = malloc((size_t)needed * sizeof(*actual));
    if (actual == NULL) {
        return false;
    }
    DWORD written = GetFinalPathNameByHandleW(native->handle, actual, needed, flags);
    const int prefix = (int)wcslen(volume);
    bool same_volume = written >= (DWORD)prefix && written < needed &&
                       CompareStringOrdinal(actual, prefix, volume, prefix, TRUE) == CSTR_EQUAL;
    free(actual);
    return same_volume;
}

static XdSourceResult check_path_identity(const XdNativeSource *native)
{
    HANDLE current = CreateFileW(native->path, FILE_READ_ATTRIBUTES,
                                FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                NULL, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, NULL);
    if (current == INVALID_HANDLE_VALUE) {
        DWORD error = GetLastError();
        return error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND
                   ? XD_SOURCE_CHANGED : XD_SOURCE_UNSTABLE;
    }
    FILE_ATTRIBUTE_TAG_INFO tag;
    XdSourceResult result = XD_SOURCE_UNSTABLE;
    if (GetFileInformationByHandleEx(current, FileAttributeTagInfo, &tag, sizeof(tag)) &&
        (tag.FileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) != 0) {
        result = XD_SOURCE_CHANGED;
    } else {
        FILE_ID_INFO id;
        if (file_identity(current, &id)) {
            result = same_id(&native->initial.id, &id) ? XD_SOURCE_OK : XD_SOURCE_CHANGED;
        }
    }
    (void)CloseHandle(current);
    return result;
}

XdSourceResult xd_native_check(XdNativeSource *native, bool check_path)
{
    FileSnapshot current;
    if (!snapshot(native->handle, &current)) {
        return XD_SOURCE_UNSTABLE;
    }
    if (current.standard.DeletePending || !same_snapshot(&native->initial, &current)) {
        return XD_SOURCE_CHANGED;
    }
    return check_path ? check_path_identity(native) : XD_SOURCE_OK;
}

void xd_native_close(XdNativeSource *native)
{
    if (native == NULL) {
        return;
    }
    if (native->event != NULL) {
        (void)CloseHandle(native->event);
    }
    if (native->handle != INVALID_HANDLE_VALUE) {
        (void)CloseHandle(native->handle);
    }
    free(native->path);
    free(native);
}

XdSourceResult xd_native_open(const XdSourcePath *path, XdSourceProfile profile,
                              XdNativeSource **out, XdSourceInfo *info)
{
    if (profile == XD_SOURCE_TRY_READ_LEASE) {
        return XD_SOURCE_UNSTABLE;
    }
    XdNativeSource *native = calloc(1, sizeof(*native));
    if (native == NULL) {
        return XD_SOURCE_OUT_OF_MEMORY;
    }
    native->handle = INVALID_HANDLE_VALUE;
    XdSourceResult result = absolute_path(path, &native->path);
    if (result != XD_SOURCE_OK) {
        xd_native_close(native);
        return result;
    }

    bool stable = profile == XD_SOURCE_REQUIRE_STABLE;
    DWORD share = stable ? FILE_SHARE_READ : FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE;
    native->handle = CreateFileW(native->path, GENERIC_READ, share, NULL, OPEN_EXISTING,
                                FILE_FLAG_OVERLAPPED | FILE_FLAG_OPEN_REPARSE_POINT, NULL);
    if (native->handle == INVALID_HANDLE_VALUE) {
        result = open_error(GetLastError(), profile);
    } else if (!snapshot(native->handle, &native->initial) || (stable && !local_ntfs(native))) {
        result = stable ? XD_SOURCE_UNSTABLE : XD_SOURCE_UNSUPPORTED;
    } else {
        native->event = CreateEventW(NULL, TRUE, FALSE, NULL);
        result = native->event == NULL ? XD_SOURCE_READ_IO : xd_native_check(native, true);
    }
    if (result != XD_SOURCE_OK) {
        xd_native_close(native);
        return result;
    }

    info->size = (uint64_t)native->initial.standard.EndOfFile.QuadPart;
    info->identity.volume = native->initial.id.VolumeSerialNumber;
    memcpy(info->identity.file, native->initial.id.FileId.Identifier, sizeof(info->identity.file));
    info->assurance = stable ? XD_SOURCE_WINDOWS_SHARED_READ_ONLY : XD_SOURCE_UNVERIFIED;
    *out = native;
    return XD_SOURCE_OK;
}

XdNativeRead xd_native_read(XdNativeSource *native, uint64_t offset, void *dest, size_t length)
{
    if (offset > (uint64_t)INT64_MAX || length > (size_t)MAXDWORD ||
        (uint64_t)length > (uint64_t)INT64_MAX - offset) {
        return (XdNativeRead){.result = XD_SOURCE_OVERFLOW};
    }
    OVERLAPPED operation = {0};
    operation.Offset = (DWORD)(offset & UINT64_C(0xffffffff));
    operation.OffsetHigh = (DWORD)(offset >> 32);
    operation.hEvent = native->event;
    if (!ResetEvent(native->event)) {
        return (XdNativeRead){.result = XD_SOURCE_READ_IO};
    }
    BOOL started = ReadFile(native->handle, dest, (DWORD)length, NULL, &operation);
    DWORD error = started ? ERROR_SUCCESS : GetLastError();
    if (started || error == ERROR_IO_PENDING) {
        DWORD count = 0;
        if (GetOverlappedResult(native->handle, &operation, &count, TRUE)) {
            return (XdNativeRead){.result = XD_SOURCE_OK, .size = (size_t)count};
        }
        error = GetLastError();
    }
    return (XdNativeRead){.result = error == ERROR_HANDLE_EOF ? XD_SOURCE_OK : XD_SOURCE_READ_IO};
}
