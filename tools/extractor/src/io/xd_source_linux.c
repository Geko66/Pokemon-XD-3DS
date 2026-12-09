/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
#include "xd_source_native.h"
#include "xd_linux_lease.h"

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <linux/magic.h>
#include <linux/openat2.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/vfs.h>
#include <unistd.h>

_Static_assert(sizeof(off_t) == sizeof(int64_t), "64-bit off_t required");
_Static_assert(sizeof(dev_t) <= sizeof(uint64_t), "unsupported dev_t");
_Static_assert(sizeof(ino_t) <= sizeof(uint64_t), "unsupported ino_t");

struct XdNativeSource {
    int root;
    int fd;
    char *relative_path;
    struct stat initial;
    XdLinuxLease *lease;
};

static XdSourceResult open_error(int error)
{
    switch (error) {
    case ENOENT:
    case ENOTDIR:
        return XD_SOURCE_NOT_FOUND;
    case EACCES:
    case EPERM:
        return XD_SOURCE_ACCESS_DENIED;
    case ENOSYS:
    case EINVAL:
    case ELOOP:
    case EXDEV:
        return XD_SOURCE_UNSTABLE;
    case ENOMEM:
        return XD_SOURCE_OUT_OF_MEMORY;
    default:
        return XD_SOURCE_READ_IO;
    }
}

static int path_handle(const XdNativeSource *native)
{
    const struct open_how how = {
        .flags = O_PATH | O_CLOEXEC,
        .resolve = RESOLVE_BENEATH | RESOLVE_NO_SYMLINKS | RESOLVE_NO_MAGICLINKS
    };
    return (int)syscall(SYS_openat2, native->root, native->relative_path, &how, sizeof(how));
}

static bool same_object(const struct stat *a, const struct stat *b)
{
    return a->st_dev == b->st_dev && a->st_ino == b->st_ino;
}

static bool same_snapshot(const struct stat *a, const struct stat *b)
{
    return same_object(a, b) && a->st_size == b->st_size &&
           a->st_mtim.tv_sec == b->st_mtim.tv_sec && a->st_mtim.tv_nsec == b->st_mtim.tv_nsec &&
           a->st_ctim.tv_sec == b->st_ctim.tv_sec && a->st_ctim.tv_nsec == b->st_ctim.tv_nsec;
}

static XdSourceResult check_path_identity(XdNativeSource *native)
{
    int fd = path_handle(native);
    if (fd == -1) {
        switch (errno) {
        case ENOENT:
        case ENOTDIR:
        case ELOOP:
        case EXDEV:
            return XD_SOURCE_CHANGED;
        default:
            return XD_SOURCE_UNSTABLE;
        }
    }
    struct stat found;
    int status = fstat(fd, &found);
    (void)close(fd);
    if (status == -1) {
        return XD_SOURCE_UNSTABLE;
    }
    return same_object(&native->initial, &found) ? XD_SOURCE_OK : XD_SOURCE_CHANGED;
}

XdSourceResult xd_native_check(XdNativeSource *native, bool check_path)
{
    struct stat current;
    if (fstat(native->fd, &current) == -1) {
        return XD_SOURCE_UNSTABLE;
    }
    if (!same_snapshot(&native->initial, &current)) {
        return XD_SOURCE_CHANGED;
    }
    if (check_path) {
        XdSourceResult checked = check_path_identity(native);
        if (checked != XD_SOURCE_OK) {
            return checked;
        }
    }
    if (native->lease != NULL && !xd_linux_lease_intact(native->lease)) {
        return XD_SOURCE_UNSTABLE;
    }
    return XD_SOURCE_OK;
}

void xd_native_close(XdNativeSource *native)
{
    if (native == NULL) {
        return;
    }
    xd_linux_lease_stop(native->lease);
    if (native->fd != -1) {
        (void)close(native->fd);
    }
    if (native->root != -1) {
        (void)close(native->root);
    }
    free(native->relative_path);
    free(native);
}

static XdSourceResult open_regular(XdNativeSource *native)
{
    int path_fd = path_handle(native);
    if (path_fd == -1) {
        return open_error(errno);
    }
    XdSourceResult result = XD_SOURCE_READ_IO;
    struct stat candidate;
    if (fstat(path_fd, &candidate) == 0) {
        if (!S_ISREG(candidate.st_mode)) {
            result = XD_SOURCE_UNSUPPORTED;
        } else {
            /* Open the exact regular inode already checked, not a second
             * resolution of the untrusted path. The proc link is our own fd.
             */
            char link[64];
            int length = snprintf(link, sizeof(link), "/proc/self/fd/%d", path_fd);
            if (length > 0 && (size_t)length < sizeof(link)) {
                native->fd = open(link, O_RDONLY | O_CLOEXEC | O_NONBLOCK);
                if (native->fd == -1) {
                    result = open_error(errno);
                } else if (fstat(native->fd, &native->initial) == 0) {
                    result = same_object(&native->initial, &candidate) &&
                             S_ISREG(native->initial.st_mode) && native->initial.st_size >= 0
                                 ? XD_SOURCE_OK : XD_SOURCE_CHANGED;
                }
            }
        }
    }
    (void)close(path_fd);
    return result;
}

static XdSourceResult start_candidate(XdNativeSource *native)
{
    struct statfs fs;
    /* Linux reports the same magic value for ext2/3/4. The fcntl calls also
     * have to succeed on this exact inode; this never admits DrvFs or 9p.
     */
    if (native->initial.st_uid != geteuid() || fstatfs(native->fd, &fs) == -1 ||
        fs.f_type != EXT4_SUPER_MAGIC || !xd_linux_lease_start(native->fd, &native->lease)) {
        return XD_SOURCE_UNSTABLE;
    }
    return XD_SOURCE_OK;
}

XdSourceResult xd_native_open(const XdSourcePath *path, XdSourceProfile profile,
                              XdNativeSource **out, XdSourceInfo *info)
{
    if (path[0] != '/' || path[1] == '\0' || path[1] == '/') {
        return XD_SOURCE_INVALID_ARGUMENT;
    }
    if (profile == XD_SOURCE_REQUIRE_STABLE) {
        return XD_SOURCE_UNSTABLE;
    }
    XdNativeSource *native = calloc(1, sizeof(*native));
    if (native == NULL) {
        return XD_SOURCE_OUT_OF_MEMORY;
    }
    native->fd = -1;
    native->root = -1;
    native->relative_path = strdup(path + 1);
    XdSourceResult result = XD_SOURCE_OUT_OF_MEMORY;
    if (native->relative_path != NULL) {
        native->root = open("/", O_PATH | O_DIRECTORY | O_CLOEXEC);
        result = native->root == -1 ? open_error(errno) : open_regular(native);
    }
    if (result == XD_SOURCE_OK && profile == XD_SOURCE_TRY_READ_LEASE) {
        result = start_candidate(native);
    }
    if (result == XD_SOURCE_OK) {
        result = xd_native_check(native, true);
    }
    if (result != XD_SOURCE_OK) {
        xd_native_close(native);
        return result;
    }

    info->size = (uint64_t)native->initial.st_size;
    info->identity.volume = (uint64_t)native->initial.st_dev;
    uint64_t inode = (uint64_t)native->initial.st_ino;
    for (size_t i = 0; i < sizeof(inode); ++i) {
        info->identity.file[i] = (unsigned char)(inode & UINT64_C(0xff));
        inode >>= CHAR_BIT;
    }
    info->assurance = native->lease == NULL ? XD_SOURCE_UNVERIFIED : XD_SOURCE_READ_LEASE_CANDIDATE;
    *out = native;
    return XD_SOURCE_OK;
}

XdNativeRead xd_native_read(XdNativeSource *native, uint64_t offset, void *dest, size_t length)
{
    if (offset > (uint64_t)INT64_MAX || length > (size_t)SSIZE_MAX ||
        (uint64_t)length > (uint64_t)INT64_MAX - offset) {
        return (XdNativeRead){.result = XD_SOURCE_OVERFLOW};
    }
    ssize_t count = pread(native->fd, dest, length, (off_t)offset);
    if (count < 0) {
        return (XdNativeRead){.result = XD_SOURCE_READ_IO, .interrupted = errno == EINTR};
    }
    return (XdNativeRead){.result = XD_SOURCE_OK, .size = (size_t)count};
}
