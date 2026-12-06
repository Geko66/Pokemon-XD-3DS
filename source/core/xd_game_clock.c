/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
#include "core/xd_game_clock.h"

void xd_clock_init(XdGameClock *clock, uint32_t vsync_rate_hz, float max_dt_vsync)
{
    clock->last_us = 0;
    clock->frame_count = 0;
    clock->vsync_rate_hz = (vsync_rate_hz == 0) ? 60u : vsync_rate_hz;
    clock->max_dt_vsync = (max_dt_vsync <= 0.0f) ? 1.0f : max_dt_vsync;
    clock->started = false;
}

void xd_clock_reset(XdGameClock *clock)
{
    clock->started = false;
}

float xd_clock_tick(XdGameClock *clock, uint64_t now_us)
{
    if (!clock->started || now_us < clock->last_us) {
        /* First frame, or the counter went backwards: one nominal frame. */
        clock->started = true;
        clock->last_us = now_us;
        return 1.0f;
    }

    uint64_t elapsed_us = now_us - clock->last_us;
    clock->last_us = now_us;
    clock->frame_count++;

    /* elapsed_seconds * vsync_rate, computed in double to keep precision. */
    double dt = (double)elapsed_us * (double)clock->vsync_rate_hz / 1000000.0;
    if (dt > (double)clock->max_dt_vsync) {
        dt = (double)clock->max_dt_vsync;
    }
    return (float)dt;
}
