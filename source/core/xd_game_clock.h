/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
/*
 * xd_game_clock.h — Frame delta expressed in "vsync units" (CORE).
 *
 * One unit is 1 / vsync_rate_hz seconds. At a 60 Hz reference, intervals of
 * 1/60 s and 1/30 s produce deltas of 1.0 and 2.0, respectively. The caller
 * supplies the reference and the timestamps. Display synchronization,
 * presentation and the cadence of logic updates are handled by the caller.
 * The prototype uses a 60 Hz reference. See docs/audit/01 for what must be
 * verified before choosing a reference for an original game version.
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
    uint32_t vsync_rate_hz; /* nominal reference used to scale elapsed time */
    float max_dt_vsync;     /* clamp (e.g. after suspend/home menu) */
    bool started;
} XdGameClock;

void xd_clock_init(XdGameClock *clock, uint32_t vsync_rate_hz, float max_dt_vsync);

/*
 * Advances the clock to now_us and returns the elapsed time in vsync units,
 * clamped to [0, max_dt_vsync]. The first call returns 1.0 (one nominal period)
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
