/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
#include "xd_disc.h"
#include "xd_source_native.h"
#include "xd_test.h"

#include <string.h>

#ifdef _WIN32
static const XdSourcePath fake_path[] = L"C:\\synthetic.bin";
#else
static const XdSourcePath fake_path[] = "/synthetic.bin";
#endif

enum { HEADER = 32768, BLOCK = 8 };

typedef enum Fault {
    NO_FAULT,
    EARLY_EOF,
    IO_AFTER_PROGRESS,
    CHANGE_IN_HEADER
} Fault;

struct XdNativeSource {
    bool open;
};

static struct XdNativeSource native;
static unsigned char container[HEADER + 2 * BLOCK + 2];
static bool raw_iso;
static bool changed;
static Fault fault;
static unsigned int native_reads;
static unsigned int payload_requests;
static unsigned int checks;
static unsigned int break_on_check;

static void reset(bool iso)
{
    CHECK(!native.open);
    raw_iso = iso;
    changed = false;
    fault = NO_FAULT;
    native_reads = 0;
    payload_requests = 0;
    checks = 0;
    break_on_check = 0;
    memset(container, 0, sizeof(container));
    memcpy(container, "CISO", 4);
    container[4] = BLOCK;
    container[8] = 1;
    container[10] = 1;
    for (size_t i = 0; i < 2 * BLOCK; ++i) {
        container[HEADER + i] = (unsigned char)(0x11u + i);
    }
    container[HEADER + 2 * BLOCK] = 0xf3;
}

XdSourceResult xd_native_open(const XdSourcePath *path, XdSourceProfile profile,
                              XdNativeSource **out, XdSourceInfo *info)
{
    CHECK(path == fake_path && !native.open && profile != XD_SOURCE_REQUIRE_STABLE);
    native.open = true;
    *info = (XdSourceInfo){.size = raw_iso ? UINT64_MAX : sizeof(container),
                           .assurance = profile == XD_SOURCE_TRY_READ_LEASE
                               ? XD_SOURCE_READ_LEASE_CANDIDATE : XD_SOURCE_UNVERIFIED};
    *out = &native;
    return XD_SOURCE_OK;
}

void xd_native_close(XdNativeSource *active)
{
    if (active != NULL) {
        CHECK(active == &native && native.open);
        native.open = false;
    }
}

XdSourceResult xd_native_check(XdNativeSource *active, bool check_path)
{
    (void)check_path;
    CHECK(active == &native && active->open);
    ++checks;
    if (changed) {
        return XD_SOURCE_CHANGED;
    }
    if (break_on_check != 0 && checks >= break_on_check) {
        return XD_SOURCE_UNSTABLE;
    }
    return XD_SOURCE_OK;
}

XdNativeRead xd_native_read(XdNativeSource *active, uint64_t offset, void *dest, size_t length)
{
    CHECK(active == &native && active->open);
    ++native_reads;
    if (offset > (uint64_t)INT64_MAX || (uint64_t)length > (uint64_t)INT64_MAX - offset) {
        return (XdNativeRead){.result = XD_SOURCE_OVERFLOW};
    }
    if (!raw_iso && offset == 0 && length == HEADER && fault == CHANGE_IN_HEADER) {
        changed = true;
    }
    if ((raw_iso && offset >= 16) || (!raw_iso && offset >= HEADER && offset < HEADER + 2 * BLOCK)) {
        ++payload_requests;
        if (fault == EARLY_EOF || fault == IO_AFTER_PROGRESS) {
            if (payload_requests > 1) {
                return (XdNativeRead){.result = fault == EARLY_EOF ? XD_SOURCE_OK : XD_SOURCE_READ_IO};
            }
            length = 1;
        }
    }
    if (raw_iso) {
        unsigned char *data = dest;
        for (size_t i = 0; i < length; ++i) {
            data[i] = (unsigned char)((offset + (uint64_t)i) & UINT64_C(0xff));
        }
    } else {
        CHECK(offset <= sizeof(container) && (uint64_t)length <= sizeof(container) - offset);
        memcpy(dest, container + (size_t)offset, length);
    }
    return (XdNativeRead){.size = length};
}

static void test_failed_read(bool iso, Fault failure, XdSourceResult expected)
{
    reset(iso);
    XdDisc disc = XD_DISC_INIT;
    CHECK(xd_disc_open(&disc, fake_path, XD_SOURCE_DIAGNOSTIC,
                       iso ? XD_DISC_ISO : XD_DISC_CISO,
                       iso ? XD_DISC_SIZE_UNSPECIFIED : 3 * BLOCK).code == XD_DISC_OK);
    fault = failure;
    unsigned char dest[12];
    memset(dest, 0xaa, sizeof(dest));
    /* For CISO, begin in a hole and then consume a partial present chunk. */
    XdDiscResult read = xd_disc_read_exact(&disc, iso ? 17u : 10u, sizeof(dest), dest, sizeof(dest));
    CHECK(read.code == XD_DISC_SOURCE_ERROR && read.source_error == expected);
    CHECK(payload_requests == 2);
    for (size_t i = 0; i < sizeof(dest); ++i) {
        CHECK(dest[i] == 0xaa);
    }
    xd_disc_close(&disc);
    CHECK(!native.open);
}

static void test_hole_and_loss(void)
{
    reset(false);
    XdDisc disc = XD_DISC_INIT;
    CHECK(xd_disc_open(&disc, fake_path, XD_SOURCE_TRY_READ_LEASE, XD_DISC_CISO, 3 * BLOCK).code ==
          XD_DISC_OK);
    XdDiscInfo info;
    CHECK(xd_disc_info(&disc, &info).code == XD_DISC_OK);
    CHECK(info.source.assurance == XD_SOURCE_READ_LEASE_CANDIDATE);
    CHECK(xd_disc_check(&disc, true).source_error == XD_SOURCE_UNSTABLE);
    unsigned int before = native_reads;
    unsigned char dest[2] = {0xaa, 0xbb};
    CHECK(xd_disc_read_exact(&disc, BLOCK, sizeof(dest), dest, sizeof(dest)).code == XD_DISC_OK);
    CHECK(dest[0] == 0 && dest[1] == 0 && native_reads == before);
    break_on_check = checks + 2; /* The final check after synthesizing zeros. */
    dest[0] = 0x7e;
    XdDiscResult error = xd_disc_read_exact(&disc, BLOCK, sizeof(dest), dest, sizeof(dest));
    CHECK(error.code == XD_DISC_SOURCE_ERROR && error.source_error == XD_SOURCE_UNSTABLE);
    CHECK(native_reads == before && dest[0] == 0x7e && !native.open);
    CHECK(xd_disc_read_exact(&disc, BLOCK, 0, NULL, 0).source_error == XD_SOURCE_UNSTABLE);
    CHECK(xd_disc_info(&disc, &info).source_error == XD_SOURCE_UNSTABLE);
    XdDiscCoverage coverage;
    CHECK(xd_disc_coverage(&disc, BLOCK, &coverage).source_error == XD_SOURCE_UNSTABLE);
    xd_disc_close(&disc);
    xd_disc_close(&disc);
}

static void test_lost_during_open(void)
{
    reset(false);
    fault = CHANGE_IN_HEADER;
    XdDisc disc = XD_DISC_INIT;
    XdDiscResult result = xd_disc_open(&disc, fake_path, XD_SOURCE_DIAGNOSTIC, XD_DISC_CISO, 3 * BLOCK);
    CHECK(result.code == XD_DISC_SOURCE_ERROR && result.source_error == XD_SOURCE_CHANGED);
    CHECK(!native.open);
    CHECK(xd_disc_check(&disc, false).code == XD_DISC_BAD_STATE);
    xd_disc_close(&disc);
}

static void test_wide_offsets(void)
{
    reset(true);
    XdDisc disc = XD_DISC_INIT;
    CHECK(xd_disc_open(&disc, fake_path, XD_SOURCE_DIAGNOSTIC, XD_DISC_ISO,
                       XD_DISC_SIZE_UNSPECIFIED).code == XD_DISC_OK);
    unsigned char bytes[2] = {0xff, 0xff};
    CHECK(xd_disc_read_exact(&disc, UINT64_C(0xffffffff), 2, bytes, 2).code == XD_DISC_OK);
    CHECK(bytes[0] == 0xff && bytes[1] == 0);
    CHECK(xd_disc_read_exact(&disc, (uint64_t)INT64_MAX - 1, 1, bytes, 2).code == XD_DISC_OK);
    CHECK(bytes[0] == 0xfe);
    CHECK(xd_disc_read_exact(&disc, (uint64_t)INT64_MAX + 1, 1, bytes, 2).source_error ==
          XD_SOURCE_OVERFLOW);
    CHECK(bytes[0] == 0xfe);
    CHECK(xd_disc_read_exact(&disc, UINT64_MAX - 1, 2, bytes, 2).code == XD_DISC_OVERFLOW);
    CHECK(xd_disc_read_exact(&disc, UINT64_MAX, 0, NULL, 0).code == XD_DISC_OK);
    CHECK(xd_disc_read_exact(&disc, 0, XD_DISC_WINDOW_MAX + UINT64_C(1), bytes, 2).code ==
          XD_DISC_LIMIT_EXCEEDED);
    xd_disc_close(&disc);
}

int main(void)
{
    test_failed_read(true, EARLY_EOF, XD_SOURCE_TRUNCATED);
    test_failed_read(false, EARLY_EOF, XD_SOURCE_TRUNCATED);
    test_failed_read(true, IO_AFTER_PROGRESS, XD_SOURCE_READ_IO);
    test_failed_read(false, IO_AFTER_PROGRESS, XD_SOURCE_READ_IO);
    test_hole_and_loss();
    test_lost_during_open();
    test_wide_offsets();
    return EXIT_SUCCESS;
}
