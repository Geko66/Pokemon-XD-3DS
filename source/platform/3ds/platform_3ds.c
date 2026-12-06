/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
/*
 * platform_3ds.c — libctru implementation of xd_platform.h.
 *
 * Input mapping (prototype; see docs/audit/05_arquitectura.md for the open
 * questions):
 *   3DS A/B/X/Y      -> GC A/B/X/Y
 *   3DS L/R          -> GC L/R (digital only: the 3DS has no analog triggers)
 *   3DS ZL/ZR (New)  -> GC Z            (Old 3DS: no Z yet, pending design)
 *   3DS START        -> GC START
 *   3DS D-pad        -> GC D-pad
 *   Circle Pad       -> GC main stick
 *   C-stick (New)    -> GC C-stick      (Old 3DS: none; Circle Pad Pro not supported yet)
 *   SELECT           -> port menu (no GC equivalent)
 */
#include <3ds.h>
#include <malloc.h>

#include "platform/xd_platform.h"

/* libctru documents the Circle Pad / C-stick range as roughly +-156. */
#define CIRCLE_PAD_RANGE 156.0f
#define STICK_DEAD_ZONE 0.12f

static XdHwInfo s_hw_info;
static uint32_t s_previous_held;

const char *xd_platform_profile_name(XdHwProfile profile)
{
    return (profile == XD_HW_NEW_3DS) ? "New 3DS" : "Old 3DS";
}

bool xd_platform_init(XdHwInfo *out_info)
{
    bool is_new_3ds = false;

    /* APT and HID are initialized by the default libctru startup code for
     * .3dsx applications; APT_CheckNew3DS only reads system state. */
    if (R_FAILED(APT_CheckNew3DS(&is_new_3ds))) {
        is_new_3ds = false;
    }

    s_hw_info.profile = is_new_3ds ? XD_HW_NEW_3DS : XD_HW_OLD_3DS;
    s_hw_info.speedup_enabled = false;
    s_hw_info.nominal_cpu_hz = (uint32_t)SYSCLOCK_ARM11;

    if (is_new_3ds) {
        /* Optional optimization (platform layer only): 804 MHz + L2 cache.
         * The game must stay correct without it. */
        osSetSpeedupEnable(true);
        s_hw_info.speedup_enabled = true;
        s_hw_info.nominal_cpu_hz = (uint32_t)SYSCLOCK_ARM11_NEW;
    }

    s_previous_held = 0;
    if (out_info) {
        *out_info = s_hw_info;
    }
    return true;
}

void xd_platform_shutdown(void)
{
    if (s_hw_info.speedup_enabled) {
        osSetSpeedupEnable(false);
        s_hw_info.speedup_enabled = false;
    }
}

bool xd_platform_main_loop(void)
{
    return aptMainLoop();
}

uint64_t xd_platform_time_us(void)
{
    /* svcGetSystemTick counts at SYSCLOCK_ARM11 (268,111,856 Hz in libctru's
     * os.h). Split the division so ticks * 1e6 never overflows 64 bits. */
    const uint64_t ticks = svcGetSystemTick();
    const uint64_t hz = (uint64_t)SYSCLOCK_ARM11;
    return (ticks / hz) * 1000000ull + ((ticks % hz) * 1000000ull) / hz;
}

static float normalize_axis(s16 value)
{
    float v = (float)value / CIRCLE_PAD_RANGE;
    if (v > 1.0f) {
        v = 1.0f;
    }
    if (v < -1.0f) {
        v = -1.0f;
    }
    return v;
}

void xd_platform_read_pad(XdPadState *pad)
{
    hidScanInput();
    const u32 keys = hidKeysHeld();

    uint32_t held = 0;
    if (keys & KEY_A)      held |= XD_PAD_A;
    if (keys & KEY_B)      held |= XD_PAD_B;
    if (keys & KEY_X)      held |= XD_PAD_X;
    if (keys & KEY_Y)      held |= XD_PAD_Y;
    if (keys & KEY_L)      held |= XD_PAD_L;
    if (keys & KEY_R)      held |= XD_PAD_R;
    if (keys & (KEY_ZL | KEY_ZR)) held |= XD_PAD_Z;
    if (keys & KEY_START)  held |= XD_PAD_START;
    if (keys & KEY_SELECT) held |= XD_PAD_PORT_MENU;
    if (keys & KEY_DUP)    held |= XD_PAD_DPAD_UP;
    if (keys & KEY_DDOWN)  held |= XD_PAD_DPAD_DOWN;
    if (keys & KEY_DLEFT)  held |= XD_PAD_DPAD_LEFT;
    if (keys & KEY_DRIGHT) held |= XD_PAD_DPAD_RIGHT;

    pad->held = held;
    xd_pad_update_edges(pad, s_previous_held);
    s_previous_held = held;

    circlePosition circle;
    hidCircleRead(&circle);
    pad->stick_x = normalize_axis(circle.dx);
    pad->stick_y = normalize_axis(circle.dy);
    xd_stick_apply_dead_zone(&pad->stick_x, &pad->stick_y, STICK_DEAD_ZONE);

    pad->has_cstick = (s_hw_info.profile == XD_HW_NEW_3DS);
    pad->cstick_x = 0.0f;
    pad->cstick_y = 0.0f;
    if (pad->has_cstick) {
        circlePosition cstick;
        hidCstickRead(&cstick);
        pad->cstick_x = normalize_axis(cstick.dx);
        pad->cstick_y = normalize_axis(cstick.dy);
        xd_stick_apply_dead_zone(&pad->cstick_x, &pad->cstick_y, STICK_DEAD_ZONE);
    }

    pad->touch_active = (keys & KEY_TOUCH) != 0;
    pad->touch_x = 0;
    pad->touch_y = 0;
    if (pad->touch_active) {
        touchPosition touch;
        hidTouchRead(&touch);
        pad->touch_x = touch.px;
        pad->touch_y = touch.py;
    }
}

void xd_platform_get_mem_stats(XdMemStats *out)
{
    struct mallinfo info = mallinfo();

    out->app_region_size = osGetMemRegionSize(MEMREGION_APPLICATION);
    out->app_region_used = osGetMemRegionUsed(MEMREGION_APPLICATION);
    out->linear_free = linearSpaceFree();
    out->vram_free = vramSpaceFree();
    out->heap_in_use = (uint32_t)info.uordblks;
}
