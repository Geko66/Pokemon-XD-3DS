/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
#include "gc_fixture.h"
#include "xd_gamecube.h"
#include "xd_source_native.h"
#include "xd_test.h"

#include <string.h>

#ifdef _WIN32
static const XdSourcePath fake_path[] = L"C:\\synthetic-gc.bin";
#else
static const XdSourcePath fake_path[] = "/synthetic-gc.bin";
#endif

struct XdNativeSource {
    bool active;
};

typedef enum Fault {
    FAULT_NONE,
    FAULT_BOOT_IO,
    FAULT_TABLE_IO,
    FAULT_SECOND_WINDOW_IO,
    FAULT_TABLE_CHANGE,
    FAULT_ROOT_CHANGED_WITHOUT_METADATA
} Fault;

static struct XdNativeSource native;
static GcFixture fixture;
static Fault fault;
static bool changed;
static unsigned int opened, closed, reads_after_fault;

XdSourceResult xd_native_open(const XdSourcePath *path, XdSourceProfile profile,
                              XdNativeSource **out, XdSourceInfo *info)
{
    CHECK(path == fake_path && !native.active && profile != XD_SOURCE_REQUIRE_STABLE);
    native.active = true;
    ++opened;
    *out = &native;
    *info = (XdSourceInfo){.size = XD_GC_NOMINAL_SIZE,
                           .assurance = profile == XD_SOURCE_TRY_READ_LEASE
                               ? XD_SOURCE_READ_LEASE_CANDIDATE : XD_SOURCE_UNVERIFIED};
    return XD_SOURCE_OK;
}

void xd_native_close(XdNativeSource *source)
{
    if (source != NULL) {
        CHECK(source == &native && native.active);
        native.active = false;
        ++closed;
    }
}

XdSourceResult xd_native_check(XdNativeSource *source, bool check_path)
{
    (void)check_path;
    CHECK(source == &native && native.active);
    return changed ? XD_SOURCE_CHANGED : XD_SOURCE_OK;
}

XdNativeRead xd_native_read(XdNativeSource *source, uint64_t offset, void *dest, size_t length)
{
    CHECK(source == &native && native.active);
    CHECK(offset <= XD_GC_NOMINAL_SIZE && length <= XD_GC_NOMINAL_SIZE - offset);
    if (fault == FAULT_BOOT_IO && offset == 0 && length == FIX_BOOT_SIZE) {
        return (XdNativeRead){.result = XD_SOURCE_READ_IO};
    }
    if (fault == FAULT_TABLE_IO) {
        if (offset > FIX_FST) {
            ++reads_after_fault;
            return (XdNativeRead){.result = XD_SOURCE_READ_IO};
        }
        if (offset == FIX_FST && length > 12) {
            length = 12;
        }
    }
    if (fault == FAULT_SECOND_WINDOW_IO && offset == FIX_FST + XD_DISC_WINDOW_MAX) {
        ++reads_after_fault;
        return (XdNativeRead){.result = XD_SOURCE_READ_IO};
    }
    memset(dest, 0, length);
    if (offset < sizeof(fixture.bytes)) {
        size_t available = sizeof(fixture.bytes) - (size_t)offset;
        memcpy(dest, fixture.bytes + (size_t)offset, length < available ? length : available);
    }
    if (offset == FIX_FST && length > 12) {
        if (fault == FAULT_TABLE_CHANGE) {
            changed = true;
        }
        if (fault == FAULT_ROOT_CHANGED_WITHOUT_METADATA) {
            ((unsigned char *)dest)[11] ^= 1u;
        }
    }
    return (XdNativeRead){.size = length};
}

static void reset(Fault next)
{
    CHECK(!native.active);
    fault = next;
    changed = false;
    reads_after_fault = 0;
    fixture_init(&fixture, "GXXP01", 0, 2);
    fixture_entry(&fixture, 1, 0, 0, FIX_FILE, 1);
    fixture_names(&fixture, 2, "f", 2);
}

static XdGcResult open_image(XdGcImage *image, XdSourceProfile profile)
{
    return xd_gc_open(image, fake_path, profile, XD_DISC_ISO, NULL);
}

static void extend_fst(void)
{
    fixture_be32(fixture.bytes + 0x428, XD_DISC_WINDOW_MAX + 32u);
    fixture_be32(fixture.bytes + 0x42c, XD_DISC_WINDOW_MAX + 32u);
    fixture_entry(&fixture, 1, 0, 0, 2u * XD_DISC_WINDOW_MAX, 1);
}

static void verify_failure(Fault injection, XdSourceResult code)
{
    reset(injection);
    if (injection == FAULT_SECOND_WINDOW_IO) {
        extend_fst();
    }
    XdGcImage image = XD_GC_IMAGE_INIT;
    XdGcResult result = open_image(&image, XD_SOURCE_DIAGNOSTIC);
    CHECK(result.code == XD_GC_DISC_ERROR && result.disc_error.code == XD_DISC_SOURCE_ERROR &&
          result.disc_error.source_error == code);
    CHECK(!native.active && image.state == NULL && opened == closed);
    if (injection == FAULT_TABLE_IO || injection == FAULT_SECOND_WINDOW_IO) {
        CHECK(reads_after_fault == 1);
    }
    XdGcInfo info = {.nominal_size = 99};
    CHECK(xd_gc_info(&image, &info).code == XD_GC_BAD_STATE && info.nominal_size == 99);
    xd_gc_close(&image);
    reset(FAULT_NONE);
    CHECK(open_image(&image, XD_SOURCE_DIAGNOSTIC).code == XD_GC_OK);
    xd_gc_close(&image);
    CHECK(opened == closed);
}

static void verify_multiple_windows(void)
{
    reset(FAULT_NONE);
    extend_fst();
    XdGcImage image = XD_GC_IMAGE_INIT;
    CHECK(open_image(&image, XD_SOURCE_DIAGNOSTIC).code == XD_GC_OK);
    XdGcInfo info;
    CHECK(xd_gc_info(&image, &info).code == XD_GC_OK);
    CHECK(info.names.size == XD_DISC_WINDOW_MAX + 8u && info.counts.entries == 2);
    xd_gc_close(&image);
    CHECK(opened == closed);
}

static void verify_later_change(XdSourceProfile profile, XdSourceAssurance assurance)
{
    reset(FAULT_NONE);
    XdGcImage image;
    xd_gc_init(&image);
    CHECK(open_image(&image, profile).code == XD_GC_OK);
    CHECK(open_image(&image, profile).code == XD_GC_BAD_STATE);
    XdGcInfo info;
    CHECK(xd_gc_info(&image, &info).code == XD_GC_OK && info.disc.source.assurance == assurance);
    XdGcResult strong = xd_gc_check(&image, true);
    CHECK(strong.code == XD_GC_DISC_ERROR && strong.disc_error.source_error == XD_SOURCE_UNSTABLE);
    XdFstEntry entry;
    CHECK(xd_gc_entry(&image, 1, &entry).code == XD_GC_OK && entry.name_length == 1);
    changed = true;
    info.nominal_size = 101;
    XdGcResult now = xd_gc_info(&image, &info);
    CHECK(now.code == XD_GC_DISC_ERROR && now.disc_error.source_error == XD_SOURCE_CHANGED);
    CHECK(info.nominal_size == 101 && !native.active && opened == closed);
    CHECK(xd_gc_entry(&image, 0, &entry).disc_error.source_error == XD_SOURCE_CHANGED);
    CHECK(entry.index == 1 && entry.name[0] == 'f');
    changed = false;
    CHECK(xd_gc_check(&image, false).disc_error.source_error == XD_SOURCE_CHANGED);
    xd_gc_close(&image);
    xd_gc_close(&image);
    xd_gc_close(NULL);
    CHECK(opened == closed);
}

int main(void)
{
    verify_failure(FAULT_BOOT_IO, XD_SOURCE_READ_IO);
    verify_failure(FAULT_TABLE_IO, XD_SOURCE_READ_IO);
    verify_failure(FAULT_SECOND_WINDOW_IO, XD_SOURCE_READ_IO);
    verify_failure(FAULT_TABLE_CHANGE, XD_SOURCE_CHANGED);
    verify_failure(FAULT_ROOT_CHANGED_WITHOUT_METADATA, XD_SOURCE_CHANGED);
    verify_later_change(XD_SOURCE_DIAGNOSTIC, XD_SOURCE_UNVERIFIED);
    verify_later_change(XD_SOURCE_TRY_READ_LEASE, XD_SOURCE_READ_LEASE_CANDIDATE);
    verify_multiple_windows();
    printf("GameCube source cases: 8, including multiple windows; balanced opens and closes: %u.\n", opened);
    return EXIT_SUCCESS;
}
