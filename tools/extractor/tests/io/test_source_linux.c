/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
#include "xd_source.h"
#include "xd_test.h"

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

enum { PATH_CAPACITY = 2048 };

static void path(char *out, const char *name)
{
    CHECK(getcwd(out, PATH_CAPACITY) != NULL);
    size_t length = strlen(out);
    CHECK(length + strlen(name) + 2 < PATH_CAPACITY);
    out[length++] = '/';
    memcpy(out + length, name, strlen(name) + 1);
}

static void create(const char *file)
{
    const unsigned char bytes[] = {7, 8, 9};
    int fd = open(file, O_CLOEXEC | O_CREAT | O_EXCL | O_WRONLY, 0600);
    CHECK(fd != -1);
    CHECK(write(fd, bytes, sizeof(bytes)) == (ssize_t)sizeof(bytes));
    CHECK(close(fd) == 0);
}

static unsigned int descriptor_count(void)
{
    DIR *dir = opendir("/proc/self/fd");
    CHECK(dir != NULL);
    unsigned int count = 0;
    while (readdir(dir) != NULL) {
        ++count;
    }
    CHECK(closedir(dir) == 0);
    return count;
}

static int test_permissions(void)
{
    if (geteuid() == 0) {
        fputs("Requires an unprivileged user\n", stderr);
        return 77;
    }
    unsigned int before = descriptor_count();
    char file[PATH_CAPACITY];
    path(file, "denied-source.bin");
    create(file);
    CHECK(chmod(file, 0) == 0);
    XdFileSource source = XD_FILE_SOURCE_INIT;
    CHECK(xd_source_open(&source, file, XD_SOURCE_DIAGNOSTIC) == XD_SOURCE_ACCESS_DENIED);
    CHECK(xd_source_open(&source, file, XD_SOURCE_TRY_READ_LEASE) == XD_SOURCE_ACCESS_DENIED);
    xd_source_close(&source);
    xd_source_close(&source);

    CHECK(chmod(file, 0600) == 0);
    char alias[PATH_CAPACITY];
    path(alias, "symlink-source.bin");
    CHECK(symlink(file, alias) == 0);
    CHECK(xd_source_open(&source, alias, XD_SOURCE_DIAGNOSTIC) == XD_SOURCE_UNSTABLE);
    CHECK(xd_source_open(&source, file, XD_SOURCE_DIAGNOSTIC) == XD_SOURCE_OK);
    CHECK(xd_source_check(&source, true) == XD_SOURCE_UNSTABLE);
    xd_source_close(&source);
    CHECK(unlink(alias) == 0 && unlink(file) == 0);
    CHECK(descriptor_count() == before);
    return EXIT_SUCCESS;
}

static void verify_incompatible_writer(XdFileSource *source, const char *file)
{
    int writer = open(file, O_CLOEXEC | O_RDWR);
    CHECK(writer != -1);
    CHECK(xd_source_open(source, file, XD_SOURCE_TRY_READ_LEASE) == XD_SOURCE_UNSTABLE);
    void *view = mmap(NULL, 3, PROT_READ | PROT_WRITE, MAP_SHARED, writer, 0);
    CHECK(view != MAP_FAILED);
    CHECK(close(writer) == 0);
    CHECK(xd_source_open(source, file, XD_SOURCE_TRY_READ_LEASE) == XD_SOURCE_UNSTABLE);
    CHECK(munmap(view, 3) == 0);
}

static bool wait_for_byte(int fd)
{
    struct pollfd event = {.fd = fd, .events = POLLIN};
    return poll(&event, 1, 2000) == 1 && (event.revents & POLLIN) != 0;
}

static void verify_break(const char *file, const char *independent)
{
    int start[2];
    int outcome[2];
    CHECK(pipe2(start, O_CLOEXEC) == 0 && pipe2(outcome, O_CLOEXEC) == 0);
    pid_t pid = fork();
    CHECK(pid != -1);
    if (pid == 0) {
        (void)close(start[1]);
        (void)close(outcome[0]);
        char request;
        if (!wait_for_byte(start[0]) || read(start[0], &request, 1) != 1) {
            _exit(2);
        }
        int writer = open(file, O_CLOEXEC | O_WRONLY | O_NONBLOCK);
        char blocked = writer == -1 && errno == EAGAIN ? 'Y' : 'N';
        if (writer != -1) {
            (void)close(writer);
        }
        if (write(outcome[1], &blocked, 1) != 1 || blocked != 'Y') {
            _exit(3);
        }
        alarm(4);
        writer = open(file, O_CLOEXEC | O_WRONLY);
        if (writer == -1 || close(writer) != 0 || write(outcome[1], "R", 1) != 1) {
            _exit(4);
        }
        _exit(0);
    }
    CHECK(close(start[0]) == 0 && close(outcome[1]) == 0);
    XdFileSource source = XD_FILE_SOURCE_INIT;
    XdFileSource other = XD_FILE_SOURCE_INIT;
    CHECK(xd_source_open(&source, file, XD_SOURCE_TRY_READ_LEASE) == XD_SOURCE_OK);
    CHECK(xd_source_open(&other, independent, XD_SOURCE_TRY_READ_LEASE) == XD_SOURCE_OK);
    XdSourceInfo info;
    CHECK(xd_source_info(&source, &info) == XD_SOURCE_OK);
    CHECK(info.assurance == XD_SOURCE_READ_LEASE_CANDIDATE);
    unsigned char byte = 0;
    CHECK(xd_source_read_exact(&source, 1, 1, &byte, 1) == XD_SOURCE_OK && byte == 8);
    CHECK(xd_source_check(&source, false) == XD_SOURCE_OK);
    CHECK(xd_source_check(&source, true) == XD_SOURCE_UNSTABLE);

    CHECK(write(start[1], "x", 1) == 1 && close(start[1]) == 0);
    CHECK(wait_for_byte(outcome[0]));
    char blocked = 'N';
    CHECK(read(outcome[0], &blocked, 1) == 1 && blocked == 'Y');
    /* No source API call has occurred since the break. The worker must
     * release the lease without waiting for a reader to revalidate.
     */
    CHECK(wait_for_byte(outcome[0]));
    char released = 'N';
    CHECK(read(outcome[0], &released, 1) == 1 && released == 'R');
    CHECK(close(outcome[0]) == 0);
    int status;
    CHECK(waitpid(pid, &status, 0) == pid && WIFEXITED(status) && WEXITSTATUS(status) == 0);

    /* A writer has already obtained access, and no explicit check or read
     * since the break has had a chance to invalidate the source.
     */
    XdSourceInfo rejected = {.size = UINT64_MAX, .assurance = XD_SOURCE_UNVERIFIED};
    CHECK(xd_source_info(&source, &rejected) == XD_SOURCE_UNSTABLE);
    CHECK(rejected.size == UINT64_MAX && rejected.assurance == XD_SOURCE_UNVERIFIED);
    CHECK(xd_source_info(&source, &rejected) == XD_SOURCE_UNSTABLE);
    byte = 0xee;
    CHECK(xd_source_read_exact(&source, 0, 1, &byte, 1) == XD_SOURCE_UNSTABLE);
    CHECK(byte == 0xee);
    CHECK(xd_source_check(&source, false) == XD_SOURCE_UNSTABLE);
    CHECK(xd_source_read_exact(&source, 0, 0, NULL, 0) == XD_SOURCE_UNSTABLE);
    CHECK(xd_source_open(&source, file, XD_SOURCE_TRY_READ_LEASE) == XD_SOURCE_BAD_STATE);
    CHECK(xd_source_check(&other, false) == XD_SOURCE_OK);
    int writer = open(file, O_WRONLY | O_NONBLOCK | O_CLOEXEC);
    CHECK(writer != -1 && close(writer) == 0);
    xd_source_close(&source);
    xd_source_close(&source);
    CHECK(xd_source_info(&source, &rejected) == XD_SOURCE_BAD_STATE);
    xd_source_close(&other);
}

static void verify_path_changed(void)
{
    char directory[PATH_CAPACITY];
    char moved[PATH_CAPACITY];
    char file[PATH_CAPACITY];
    char moved_file[PATH_CAPACITY];
    path(directory, "lease-parent");
    path(moved, "lease-parent-moved");
    path(file, "lease-parent/data");
    path(moved_file, "lease-parent-moved/data");
    CHECK(mkdir(directory, 0700) == 0);
    create(file);

    XdFileSource source = XD_FILE_SOURCE_INIT;
    CHECK(xd_source_open(&source, file, XD_SOURCE_TRY_READ_LEASE) == XD_SOURCE_OK);
    /* Renaming the parent leaves file metadata alone. Identity through the
     * original path must still be checked separately from the retained fd.
     */
    CHECK(rename(directory, moved) == 0);
    CHECK(mkdir(directory, 0700) == 0);
    create(file);
    CHECK(xd_source_check(&source, false) == XD_SOURCE_CHANGED);
    CHECK(xd_source_check(&source, false) == XD_SOURCE_CHANGED);
    xd_source_close(&source);

    CHECK(unlink(file) == 0 && unlink(moved_file) == 0);
    CHECK(rmdir(directory) == 0 && rmdir(moved) == 0);
}

static int test_leases(void)
{
    if (geteuid() == 0) {
        fputs("Requires an unprivileged user on a filesystem with leases\n", stderr);
        return 77;
    }
    unsigned int before = descriptor_count();
    char file[PATH_CAPACITY];
    char other[PATH_CAPACITY];
    path(file, "lease-owned.bin");
    path(other, "lease-independent.bin");
    create(file);
    create(other);

    XdFileSource source = XD_FILE_SOURCE_INIT;
    CHECK(xd_source_open(&source, file, XD_SOURCE_REQUIRE_STABLE) == XD_SOURCE_UNSTABLE);
    XdSourceResult candidate = xd_source_open(&source, file, XD_SOURCE_TRY_READ_LEASE);
    if (candidate == XD_SOURCE_UNSTABLE && getenv("XD_TEST_REQUIRE_LEASE") == NULL) {
        CHECK(unlink(file) == 0 && unlink(other) == 0);
        fputs("Filesystem or OS rejected the candidate lease\n", stderr);
        return 77;
    }
    CHECK(candidate == XD_SOURCE_OK);
    xd_source_close(&source);
    verify_incompatible_writer(&source, file);
    verify_break(file, other);
    verify_path_changed();
    CHECK(unlink(file) == 0 && unlink(other) == 0);
    CHECK(descriptor_count() == before);
    return EXIT_SUCCESS;
}

static int test_foreign(void)
{
    const char *foreign = getenv("XD_TEST_FOREIGN_SOURCE");
    if (foreign == NULL || geteuid() == 0) {
        fputs("Requires a readable synthetic file with a different owner\n", stderr);
        return 77;
    }
    struct stat status;
    CHECK(stat(foreign, &status) == 0 && status.st_uid != geteuid());
    XdFileSource source = XD_FILE_SOURCE_INIT;
    CHECK(xd_source_open(&source, foreign, XD_SOURCE_DIAGNOSTIC) == XD_SOURCE_OK);
    xd_source_close(&source);
    CHECK(xd_source_open(&source, foreign, XD_SOURCE_TRY_READ_LEASE) == XD_SOURCE_UNSTABLE);
    xd_source_close(&source);
    return EXIT_SUCCESS;
}

int main(int argc, char **argv)
{
    CHECK(argc == 2);
    if (strcmp(argv[1], "lease") == 0) {
        return test_leases();
    }
    if (strcmp(argv[1], "foreign") == 0) {
        return test_foreign();
    }
    CHECK(strcmp(argv[1], "permissions") == 0);
    return test_permissions();
}
