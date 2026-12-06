/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
/*
 * xd_platform.h — Platform layer interface (PLATFORM).
 *
 * Everything that touches libctru (system services, HID, timers, memory
 * queries, hardware detection) is implemented behind this interface in
 * source/platform/3ds/. Game and core code include only this header.
 *
 * Hardware profile is detected at run time: ONE .3dsx runs on Old 3DS and
 * New 3DS. New-3DS-only features are optional optimizations, never required.
 */
#ifndef XD_PLATFORM_H
#define XD_PLATFORM_H

#include <stdbool.h>
#include <stdint.h>

#include "core/xd_input.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum XdHwProfile {
    XD_HW_OLD_3DS = 0,   /* 3DS, 3DS XL, 2DS */
    XD_HW_NEW_3DS = 1    /* New 3DS, New 3DS XL, New 2DS XL */
} XdHwProfile;

typedef struct XdHwInfo {
    XdHwProfile profile;
    bool speedup_enabled;     /* New 3DS: 804 MHz + L2 requested via osSetSpeedupEnable */
    uint32_t nominal_cpu_hz;  /* libctru SYSCLOCK_ARM11 or SYSCLOCK_ARM11_NEW */
} XdHwInfo;

/* All values in bytes, read from the running system (not hard-coded). */
typedef struct XdMemStats {
    uint32_t app_region_size;  /* osGetMemRegionSize(MEMREGION_APPLICATION) */
    uint32_t app_region_used;  /* osGetMemRegionUsed(MEMREGION_APPLICATION) */
    uint32_t linear_free;      /* linearSpaceFree(): GPU-visible heap */
    uint32_t vram_free;        /* vramSpaceFree() */
    uint32_t heap_in_use;      /* newlib mallinfo().uordblks */
} XdMemStats;

bool xd_platform_init(XdHwInfo *out_info);
void xd_platform_shutdown(void);

/* Returns false when the system asks the application to quit. */
bool xd_platform_main_loop(void);

/* Monotonic microseconds since an arbitrary origin. */
uint64_t xd_platform_time_us(void);

/* Reads HID into the abstract pad (also computes pressed/released edges). */
void xd_platform_read_pad(XdPadState *pad);

void xd_platform_get_mem_stats(XdMemStats *out);

const char *xd_platform_profile_name(XdHwProfile profile);

#ifdef __cplusplus
}
#endif

#endif /* XD_PLATFORM_H */
