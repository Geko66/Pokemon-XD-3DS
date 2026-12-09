/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
#include "xd_source_native.h"
#include "xd_source_window.h"
#include "xd_test.h"

#include <string.h>

#ifdef _WIN32
static const XdSourcePath fake_path[] = L"C:\\synthetic.raw";
#else
static const XdSourcePath fake_path[] = "/synthetic.raw";
#endif

typedef enum Fault {
    SHORT,
    ONCE_INTERRUPTED,
    ALWAYS_INTERRUPTED,
    EARLY_EOF,
    IO_AFTER_PROGRESS,
    BREAK_DURING_READ,
    PATH_SWITCH_IN_WINDOW,
    HOST_NARROW
} Fault;

struct XdNativeSource {
    size_t calls;
};

static Fault fault;
static unsigned int native_open_files;
static unsigned int path_checks;
static unsigned int native_reads;
static bool fail_open;
static bool guarantee;
static bool changed_between_samples;
static uint64_t size = UINT64_MAX;

XdSourceResult xd_native_open(const XdSourcePath *path, XdSourceProfile profile,
                              XdNativeSource **out, XdSourceInfo *info)
{
    CHECK(path == fake_path);
    if (profile == XD_SOURCE_REQUIRE_STABLE && !guarantee) {
        return XD_SOURCE_UNSTABLE;
    }
    XdNativeSource *allocated = calloc(1, sizeof(*allocated));
    CHECK(allocated != NULL);
    ++native_open_files;
    if (fail_open) {
        xd_native_close(allocated);
        return XD_SOURCE_READ_IO;
    }
    *out = allocated;
    *info = (XdSourceInfo){.size = size, .assurance = guarantee ?
                           XD_SOURCE_WINDOWS_SHARED_READ_ONLY : XD_SOURCE_UNVERIFIED};
    return XD_SOURCE_OK;
}

void xd_native_close(XdNativeSource *native)
{
    if (native != NULL) {
        CHECK(native_open_files != 0);
        --native_open_files;
        free(native);
    }
}

XdSourceResult xd_native_check(XdNativeSource *native, bool check_path)
{
    if (check_path) {
        ++path_checks;
    }
    if (fault == BREAK_DURING_READ && native->calls > 0) {
        return XD_SOURCE_UNSTABLE;
    }
    if (fault == PATH_SWITCH_IN_WINDOW && native->calls > 0 && check_path) {
        return XD_SOURCE_CHANGED;
    }
    return XD_SOURCE_OK;
}

XdNativeRead xd_native_read(XdNativeSource *native, uint64_t offset, void *dest, size_t length)
{
    ++native_reads;
    ++native->calls;
    if (fault == HOST_NARROW && offset > (uint64_t)INT64_MAX) {
        return (XdNativeRead){.result = XD_SOURCE_OVERFLOW};
    }
    if (fault == ALWAYS_INTERRUPTED || (fault == ONCE_INTERRUPTED && native->calls == 1)) {
        return (XdNativeRead){.interrupted = true};
    }
    if (native->calls > 1) {
        if (fault == EARLY_EOF) {
            return (XdNativeRead){.result = XD_SOURCE_OK};
        }
        if (fault == IO_AFTER_PROGRESS) {
            return (XdNativeRead){.result = XD_SOURCE_READ_IO};
        }
    }
    unsigned char *byte = dest;
    CHECK(length > 0);
    *byte = (unsigned char)((offset & UINT64_C(0xff)) + (changed_between_samples ? 1u : 0u));
    return (XdNativeRead){.size = 1};
}

static void test_transfer(Fault scenario, XdSourceResult expected)
{
    XdFileSource source = XD_FILE_SOURCE_INIT;
    fault = scenario;
    CHECK(xd_source_open(&source, fake_path, XD_SOURCE_DIAGNOSTIC) == XD_SOURCE_OK);
    unsigned char bytes[4] = {0xaa, 0xaa, 0xaa, 0xaa};
    CHECK(xd_source_read_exact(&source, 1, sizeof(bytes), bytes, sizeof(bytes)) == expected);
    if (expected == XD_SOURCE_OK) {
        const unsigned char known[] = {1, 2, 3, 4};
        CHECK(memcmp(bytes, known, sizeof(bytes)) == 0);
    } else {
        const unsigned char sentinel[] = {0xaa, 0xaa, 0xaa, 0xaa};
        CHECK(memcmp(bytes, sentinel, sizeof(bytes)) == 0);
    }

    if (expected == XD_SOURCE_CHANGED || expected == XD_SOURCE_UNSTABLE) {
        CHECK(native_open_files == 0);
        fault = SHORT;
        XdSourceInfo rejected = {.size = 2};
        CHECK(xd_source_info(&source, &rejected) == expected && rejected.size == 2);
        CHECK(xd_source_check(&source, false) == expected);
        CHECK(xd_source_read_exact(&source, 0, 0, NULL, 0) == expected);
        CHECK(xd_source_open(&source, fake_path, XD_SOURCE_DIAGNOSTIC) == XD_SOURCE_BAD_STATE);
    }
    xd_source_close(&source);
    xd_source_close(&source);
    CHECK(native_open_files == 0);
}

static void test_policy_and_limits(void)
{
    XdFileSource source;
    xd_source_init(&source);
    guarantee = false;
    fail_open = true;
    CHECK(xd_source_open(&source, fake_path, XD_SOURCE_DIAGNOSTIC) == XD_SOURCE_READ_IO);
    CHECK(native_open_files == 0);
    xd_source_close(&source);
    fail_open = false;
    CHECK(xd_source_open(&source, fake_path, XD_SOURCE_REQUIRE_STABLE) == XD_SOURCE_UNSTABLE);
    CHECK(xd_source_open(&source, fake_path, XD_SOURCE_DIAGNOSTIC) == XD_SOURCE_OK);
    CHECK(xd_source_check(&source, true) == XD_SOURCE_UNSTABLE);
    CHECK(xd_source_check(&source, false) == XD_SOURCE_OK);

    unsigned int transfers_before = native_reads;
    unsigned int paths_before = path_checks;
    CHECK(xd_source_read_exact(&source, UINT64_MAX, 0, NULL, 0) == XD_SOURCE_OK);
    CHECK(native_reads == transfers_before && path_checks == paths_before);
    unsigned char bytes[4] = {0};
    CHECK(xd_source_read_exact(&source, UINT64_MAX, 1, bytes, 4) == XD_SOURCE_OVERFLOW);
    CHECK(xd_source_read_exact(&source, 0, XD_SOURCE_WINDOW_MAX + UINT64_C(1), bytes, 4)
          == XD_SOURCE_LIMIT_EXCEEDED);
    CHECK(xd_source_read_exact(&source, 1, 4, bytes, 3) == XD_SOURCE_INVALID_ARGUMENT);
    CHECK(xd_source_read_exact(&source, 1, 4, NULL, 4) == XD_SOURCE_INVALID_ARGUMENT);
    CHECK(native_reads == transfers_before);
    fault = HOST_NARROW;
    CHECK(xd_source_read_exact(&source, (uint64_t)INT64_MAX + 1, 4, bytes, 4)
          == XD_SOURCE_OVERFLOW);
    CHECK(bytes[0] == 0);
    size_t done = 77;
    fault = SHORT;
    CHECK(xd_source_read_some(&source, UINT64_C(0x100000005), 4, bytes, 4, &done) == XD_SOURCE_OK);
    CHECK(done == 1 && bytes[0] == 5);
    CHECK(xd_source_read_some(&source, 0, 0, NULL, 0, NULL) == XD_SOURCE_INVALID_ARGUMENT);
    xd_source_close(&source);

    guarantee = true;
    size = 8;
    CHECK(xd_source_open(&source, fake_path, XD_SOURCE_REQUIRE_STABLE) == XD_SOURCE_OK);
    CHECK(xd_source_check(&source, true) == XD_SOURCE_OK);
    CHECK(xd_source_read_exact(&source, 9, 0, NULL, 0) == XD_SOURCE_OUT_OF_RANGE);
    XdBinaryReader reader = {0};
    fault = EARLY_EOF;
    CHECK(xd_source_read_window(&source, 1, 4, bytes, 4, &reader) == XD_SOURCE_TRUNCATED);
    CHECK(!reader.initialized);
    xd_source_close(&source);
}

static void test_diagnostic_equal_samples(void)
{
    XdFileSource source = XD_FILE_SOURCE_INIT;
    XdSourceInfo info;
    unsigned char byte = 0;
    guarantee = false;
    fault = SHORT;
    CHECK(xd_source_open(&source, fake_path, XD_SOURCE_DIAGNOSTIC) == XD_SOURCE_OK);
    CHECK(xd_source_info(&source, &info) == XD_SOURCE_OK && info.assurance == XD_SOURCE_UNVERIFIED);
    CHECK(xd_source_read_exact(&source, 1, 1, &byte, 1) == XD_SOURCE_OK && byte == 1);
    changed_between_samples = true;
    CHECK(xd_source_info(&source, &info) == XD_SOURCE_OK && info.assurance == XD_SOURCE_UNVERIFIED);
    CHECK(xd_source_check(&source, true) == XD_SOURCE_UNSTABLE);
    CHECK(xd_source_read_exact(&source, 1, 1, &byte, 1) == XD_SOURCE_OK && byte == 2);
    CHECK(xd_source_info(&source, &info) == XD_SOURCE_OK && info.assurance == XD_SOURCE_UNVERIFIED);
    changed_between_samples = false;
    xd_source_close(&source);
}

int main(void)
{
    test_transfer(SHORT, XD_SOURCE_OK);
    test_transfer(ONCE_INTERRUPTED, XD_SOURCE_OK);
    test_transfer(ALWAYS_INTERRUPTED, XD_SOURCE_READ_IO);
    test_transfer(EARLY_EOF, XD_SOURCE_TRUNCATED);
    test_transfer(IO_AFTER_PROGRESS, XD_SOURCE_READ_IO);
    test_transfer(BREAK_DURING_READ, XD_SOURCE_UNSTABLE);
    test_transfer(PATH_SWITCH_IN_WINDOW, XD_SOURCE_CHANGED);
    test_diagnostic_equal_samples();
    test_policy_and_limits();
    CHECK(native_open_files == 0);
    return EXIT_SUCCESS;
}
