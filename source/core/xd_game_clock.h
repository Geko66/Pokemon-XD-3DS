/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
/*
 * xd_game_clock.h — Frame delta expressed in "vsync units" (CORE).
 *
 * Behaviour being reproduced (documented in docs/audit/01, from a reading of
 * Pokemon-XD-Decomp GSgfxM/video.cpp and docs/port/time_reads_summary.md;
 * no decomp code is included here): the original game is time-based. The
 * frame delta it hands to animation, movement, camera, text and fades is the
 * elapsed hardware-timer time since the previous finished frame, divided by
 * the timer time of one video field at 60 Hz (NTSC) or 50 Hz (PAL). So
 * dt == 1.0 at 60 fps and 2.0 in scenes the game locks to 30 fps.
 *
 * This clock reproduces that contract from a platform microsecond counter so
 * that, when game code is ported, it receives the same kind of value it
 * received on GameCube. It is pure C with no platform dependency.
 */
#ifndef XD_CORE_GAME_CLOCK_H
#define XD_CORE_GAME_CLOCK_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct XdGameClock {
    uint64_t last_us;       /* timestamp of the previous tick */
    uint64_t frame_count;   /* number of ticks after the first */
    uint32_t vsync_rate_hz; /* 60 (NTSC) or 50 (PAL) */
    float max_dt_vsync;     /* clamp (e.g. after suspend/home menu) */
    bool started;
} XdGameClock;

void xd_clock_init(XdGameClock *clock, uint32_t vsync_rate_hz, float max_dt_vsync);

/*
 * Advances the clock to now_us and returns the elapsed time in vsync units,
 * clamped to [0, max_dt_vsync]. The first call returns 1.0 (one nominal frame)
 * because there is no previous timestamp to measure against.
 */
float xd_clock_tick(XdGameClock *clock, uint64_t now_us);

/* Forgets the previous timestamp: the next tick returns 1.0 again. Use it
 * after the app was suspended (HOME menu, sleep) so the pause is not counted. */
void xd_clock_reset(XdGameClock *clock);

#ifdef __cplusplus
}
#endif

#endif /* XD_CORE_GAME_CLOCK_H */
