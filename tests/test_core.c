/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
/*
 * test_core.c — Host unit tests for the platform-independent core.
 * Build and run: `make test` from the project root (or `make` in tests/).
 */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "core/xd_game_clock.h"
#include "core/xd_input.h"
#include "core/xd_profiler.h"
#include "core/xd_test_scene.h"

static int g_failures;
static int g_checks;

#define CHECK(cond)                                                        \
    do {                                                                   \
        g_checks++;                                                        \
        if (!(cond)) {                                                     \
            g_failures++;                                                  \
            fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
        }                                                                  \
    } while (0)

#define CHECK_NEAR(a, b, eps) CHECK(fabs((double)(a) - (double)(b)) <= (eps))

static void test_clock_first_tick_is_one_frame(void)
{
    XdGameClock c;
    xd_clock_init(&c, 60, 4.0f);
    CHECK_NEAR(xd_clock_tick(&c, 123456789ull), 1.0, 1e-6);
}

static void test_clock_60fps_and_30fps(void)
{
    XdGameClock c;
    xd_clock_init(&c, 60, 4.0f);
    xd_clock_tick(&c, 0);
    /* 1/60 s = 16666.67 us -> 1.0 vsync */
    CHECK_NEAR(xd_clock_tick(&c, 16667), 1.0, 1e-3);
    /* 1/30 s -> 2.0 vsync units at a 60 Hz reference. */
    CHECK_NEAR(xd_clock_tick(&c, 16667 + 33333), 2.0, 1e-3);
    CHECK(c.frame_count == 2);
}

static void test_clock_50hz_reference(void)
{
    XdGameClock c;
    xd_clock_init(&c, 50, 4.0f);
    xd_clock_tick(&c, 0);
    CHECK_NEAR(xd_clock_tick(&c, 20000), 1.0, 1e-6); /* 1/50 s */
}

static void test_clock_clamp_and_reset(void)
{
    XdGameClock c;
    xd_clock_init(&c, 60, 4.0f);
    xd_clock_tick(&c, 0);
    CHECK_NEAR(xd_clock_tick(&c, 10000000ull), 4.0, 1e-6); /* 10 s clamped */
    xd_clock_reset(&c);
    CHECK_NEAR(xd_clock_tick(&c, 99999999ull), 1.0, 1e-6);
    /* Counter going backwards is treated as a fresh start. */
    CHECK_NEAR(xd_clock_tick(&c, 5ull), 1.0, 1e-6);
}

static void test_clock_large_timestamps(void)
{
    /* ~30 days in microseconds: no overflow/precision issue in the delta. */
    XdGameClock c;
    const uint64_t base = 30ull * 24ull * 3600ull * 1000000ull;
    xd_clock_init(&c, 60, 4.0f);
    xd_clock_tick(&c, base);
    CHECK_NEAR(xd_clock_tick(&c, base + 16667), 1.0, 1e-3);
}

static void test_pad_edges(void)
{
    XdPadState p;
    memset(&p, 0, sizeof(p));
    p.held = XD_PAD_A | XD_PAD_B;
    xd_pad_update_edges(&p, XD_PAD_B | XD_PAD_START);
    CHECK(p.pressed == XD_PAD_A);
    CHECK(p.released == XD_PAD_START);
}

static void test_dead_zone(void)
{
    float x = 0.05f, y = 0.05f;
    xd_stick_apply_dead_zone(&x, &y, 0.12f);
    CHECK(x == 0.0f && y == 0.0f);

    x = 1.0f; y = 0.0f;
    xd_stick_apply_dead_zone(&x, &y, 0.12f);
    CHECK_NEAR(x, 1.0, 1e-6);
    CHECK_NEAR(y, 0.0, 1e-6);

    /* Diagonal beyond the unit circle is clamped to magnitude 1. */
    x = 1.0f; y = 1.0f;
    xd_stick_apply_dead_zone(&x, &y, 0.12f);
    CHECK_NEAR(sqrt(x * x + y * y), 1.0, 1e-5);

    /* Half-way between dead zone and edge maps to 0.5. */
    x = 0.56f; y = 0.0f;
    xd_stick_apply_dead_zone(&x, &y, 0.12f);
    CHECK_NEAR(x, 0.5, 1e-5);
}

static void test_frame_stats(void)
{
    XdFrameStats s;
    XdFrameSummary sum;
    xd_frame_stats_init(&s);
    xd_frame_stats_summarize(&s, &sum);
    CHECK(sum.samples == 0 && sum.fps == 0.0f);

    xd_frame_stats_push(&s, 16000);
    xd_frame_stats_push(&s, 17000);
    xd_frame_stats_push(&s, 18000);
    xd_frame_stats_summarize(&s, &sum);
    CHECK(sum.samples == 3);
    CHECK(sum.min_us == 16000 && sum.max_us == 18000 && sum.avg_us == 17000);
    CHECK_NEAR(sum.fps, 1000000.0 / 17000.0, 1e-2);

    /* Ring buffer keeps only the newest XD_FRAME_HISTORY samples. */
    xd_frame_stats_init(&s);
    for (uint32_t i = 0; i < XD_FRAME_HISTORY; ++i) {
        xd_frame_stats_push(&s, 50000);
    }
    for (uint32_t i = 0; i < XD_FRAME_HISTORY; ++i) {
        xd_frame_stats_push(&s, 33333);
    }
    xd_frame_stats_summarize(&s, &sum);
    CHECK(sum.samples == XD_FRAME_HISTORY);
    CHECK(sum.max_us == 33333 && sum.min_us == 33333);
}

static void test_profiler(void)
{
    XdProfiler p;
    xd_prof_init(&p, 2);
    int a = xd_prof_register(&p, "a");
    CHECK(a == 0);

    xd_prof_begin(&p, a, 100);
    xd_prof_end(&p, a, 300);    /* 200 us */
    xd_prof_begin(&p, a, 400);
    xd_prof_end(&p, a, 500);    /* +100 us in the same frame */
    xd_prof_end_frame(&p);
    CHECK(p.sections[a].last_us == 300);
    CHECK(p.sections[a].avg_us == 0); /* window of 2 not complete yet */

    xd_prof_begin(&p, a, 1000);
    xd_prof_end(&p, a, 1100);   /* 100 us */
    xd_prof_end_frame(&p);
    CHECK(p.sections[a].avg_us == 200); /* (300 + 100) / 2 */

    /* Table full and invalid ids are handled. */
    for (int i = 1; i < (int)XD_PROF_MAX_SECTIONS; ++i) {
        CHECK(xd_prof_register(&p, "x") == i);
    }
    CHECK(xd_prof_register(&p, "overflow") == -1);
    xd_prof_begin(&p, -1, 0);
    xd_prof_end(&p, 99, 0);
}

static void test_scene_rate_independence(void)
{
    /* Two 30 fps frames (dt 2.0) must equal four 60 fps frames (dt 1.0). */
    XdTestScene s60, s30;
    XdPadState pad;
    memset(&pad, 0, sizeof(pad));
    xd_test_scene_init(&s60);
    xd_test_scene_init(&s30);
    for (int i = 0; i < 4; ++i) {
        xd_test_scene_update(&s60, &pad, 1.0f);
    }
    for (int i = 0; i < 2; ++i) {
        xd_test_scene_update(&s30, &pad, 2.0f);
    }
    CHECK_NEAR(s60.angle_x, s30.angle_x, 1e-5);
    CHECK_NEAR(s60.angle_y, s30.angle_y, 1e-5);
}

static void test_scene_controls(void)
{
    XdTestScene s;
    XdPadState pad;
    memset(&pad, 0, sizeof(pad));
    xd_test_scene_init(&s);

    pad.pressed = XD_PAD_A;
    xd_test_scene_update(&s, &pad, 1.0f);
    CHECK(!s.auto_rotate);

    pad.pressed = XD_PAD_DPAD_UP;
    for (int i = 0; i < 20; ++i) {
        xd_test_scene_update(&s, &pad, 1.0f);
    }
    CHECK(s.cube_count == XD_TEST_SCENE_MAX_CUBES);

    pad.pressed = 0;
    pad.held = XD_PAD_R;
    for (int i = 0; i < 1000; ++i) {
        xd_test_scene_update(&s, &pad, 1.0f);
    }
    CHECK_NEAR(s.distance, XD_TEST_SCENE_MIN_DISTANCE, 1e-6);

    pad.held = 0;
    pad.pressed = XD_PAD_B;
    xd_test_scene_update(&s, &pad, 1.0f);
    CHECK(s.cube_count == 1 && s.auto_rotate);
}

int main(void)
{
    test_clock_first_tick_is_one_frame();
    test_clock_60fps_and_30fps();
    test_clock_50hz_reference();
    test_clock_clamp_and_reset();
    test_clock_large_timestamps();
    test_pad_edges();
    test_dead_zone();
    test_frame_stats();
    test_profiler();
    test_scene_rate_independence();
    test_scene_controls();

    printf("core tests: %d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
