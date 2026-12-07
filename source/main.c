/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
/*
 * main.c — Milestone 0 entry point: minimal homebrew that validates the
 * platform layer (hardware detection, input, timing, memory queries), the
 * citro3d render path and the debug UI on Old 3DS and New 3DS.
 *
 * This file only wires subsystems together. It contains no libctru calls:
 * those live in source/platform/3ds/.
 */
#include <stdbool.h>
#include <stdint.h>

#include "core/xd_game_clock.h"
#include "core/xd_input.h"
#include "core/xd_profiler.h"
#include "core/xd_test_scene.h"
#include "platform/xd_gfx.h"
#include "platform/xd_platform.h"
#include "platform/xd_ui.h"

#define UI_REFRESH_FRAMES 10u      /* redraw the text console every N frames */
#define CLOCK_MAX_DT_VSYNC 4.0f    /* clamp long pauses (HOME menu, sleep) */
#define PAUSE_RESET_US 500000ull   /* a frame longer than this resets the clock */

int main(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    XdHwInfo hw;
    if (!xd_platform_init(&hw)) {
        return 1;
    }
    if (!xd_gfx_init()) {
        xd_platform_shutdown();
        return 1;
    }
    xd_ui_init();

    XdGameClock clock;
    /* Nominal reference for the delta. The scene updates once per loop iteration. */
    xd_clock_init(&clock, 60u, CLOCK_MAX_DT_VSYNC);

    XdProfiler prof;
    xd_prof_init(&prof, 30u);
    const int prof_update = xd_prof_register(&prof, "update");
    const int prof_render = xd_prof_register(&prof, "render");

    XdFrameStats frame_stats;
    xd_frame_stats_init(&frame_stats);

    XdTestScene scene;
    xd_test_scene_init(&scene);

    XdPadState pad = {0};
    XdGpuStats gpu = {0};
    XdMemStats mem = {0};
    XdFrameSummary summary = {0};

    uint64_t previous_frame_us = xd_platform_time_us();
    uint32_t frame_index = 0;
    float dt_vsync = 1.0f;

    while (xd_platform_main_loop()) {
        const uint64_t frame_start_us = xd_platform_time_us();
        const uint64_t frame_us = frame_start_us - previous_frame_us;
        previous_frame_us = frame_start_us;

        if (frame_index > 0) {
            if (frame_us > PAUSE_RESET_US) {
                /* Suspended (HOME menu / sleep): do not count the pause. */
                xd_clock_reset(&clock);
            } else {
                xd_frame_stats_push(&frame_stats, (uint32_t)frame_us);
            }
        }
        dt_vsync = xd_clock_tick(&clock, frame_start_us);

        xd_prof_begin(&prof, prof_update, xd_platform_time_us());
        xd_platform_read_pad(&pad);
        const uint32_t exit_combo = XD_PAD_START | XD_PAD_PORT_MENU;
        if ((pad.held & exit_combo) == exit_combo) {
            break;
        }
        xd_test_scene_update(&scene, &pad, dt_vsync);
        xd_prof_end(&prof, prof_update, xd_platform_time_us());

        xd_prof_begin(&prof, prof_render, xd_platform_time_us());
        xd_gfx_render_test_scene(&scene);  /* elapsed time includes display and queue waits */
        xd_prof_end(&prof, prof_render, xd_platform_time_us());

        xd_prof_end_frame(&prof);

        if (frame_index % UI_REFRESH_FRAMES == 0) {
            xd_gfx_get_stats(&gpu);
            xd_platform_get_mem_stats(&mem);
            xd_frame_stats_summarize(&frame_stats, &summary);

            XdDebugInfo info = {
                .hw = &hw,
                .pad = &pad,
                .frames = &summary,
                .gpu = &gpu,
                .mem = &mem,
                .prof = &prof,
                .scene = &scene,
                .dt_vsync = dt_vsync,
            };
            xd_ui_draw_debug(&info);
        }
        frame_index++;
    }

    xd_gfx_shutdown();
    xd_platform_shutdown();
    return 0;
}
