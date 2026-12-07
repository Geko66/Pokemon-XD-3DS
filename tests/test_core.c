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

#include "core/xd_binary_reader.h"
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

static void check_binary_cursor(const XdBinaryReader *reader, size_t position, size_t remaining)
{
    size_t actual = SIZE_MAX;
    CHECK(xd_binary_reader_position(reader, &actual) && actual == position);
    actual = SIZE_MAX;
    CHECK(xd_binary_reader_remaining(reader, &actual) && actual == remaining);
}

static void test_binary_initialization(void)
{
    const unsigned char data[] = {0x12, 0x34};
    XdBinaryReader reader = {0};
    size_t output = SIZE_MAX;
    uint8_t byte = 0xff;

    CHECK(!xd_binary_reader_position(&reader, &output) && output == SIZE_MAX);
    CHECK(!xd_binary_reader_init(NULL, data, sizeof(data)));
    CHECK(xd_binary_reader_init(&reader, data, sizeof(data)));
    check_binary_cursor(&reader, 0, sizeof(data));
    CHECK(xd_binary_reader_skip(&reader, 1));

    CHECK(!xd_binary_reader_init(&reader, NULL, 1));
    CHECK(!xd_binary_reader_position(&reader, &output) && output == SIZE_MAX);
    CHECK(!xd_binary_reader_remaining(&reader, &output) && output == SIZE_MAX);
    CHECK(!xd_binary_reader_seek(&reader, 0));
    CHECK(!xd_binary_reader_skip(&reader, 0));
    CHECK(!xd_binary_reader_read_u8(&reader, &byte) && byte == 0xff);
    CHECK(!xd_binary_reader_copy(&reader, NULL, 0, 0));

    CHECK(xd_binary_reader_init(&reader, data, sizeof(data)));
    check_binary_cursor(&reader, 0, sizeof(data));
}

static void test_binary_empty(void)
{
    XdBinaryReader reader;
    uint8_t byte = 0xa5;

    CHECK(xd_binary_reader_init(&reader, NULL, 0));
    check_binary_cursor(&reader, 0, 0);
    CHECK(xd_binary_reader_seek(&reader, 0));
    CHECK(xd_binary_reader_skip(&reader, 0));
    CHECK(xd_binary_reader_copy(&reader, NULL, 0, 0));
    CHECK(!xd_binary_reader_seek(&reader, 1));
    CHECK(!xd_binary_reader_skip(&reader, 1));
    CHECK(!xd_binary_reader_read_u8(&reader, &byte) && byte == 0xa5);
    CHECK(!xd_binary_reader_copy(&reader, &byte, sizeof(byte), 1) && byte == 0xa5);
    check_binary_cursor(&reader, 0, 0);

    CHECK(xd_binary_reader_init(&reader, &byte, 0));
    check_binary_cursor(&reader, 0, 0);
    CHECK(xd_binary_reader_copy(&reader, NULL, 5, 0));
}

static void test_binary_consecutive_reads(void)
{
    /* All multibyte reads start at odd offsets. */
    _Alignas(uint64_t) const unsigned char data[] = {
        0xa5,
        0x80, 0x01,
        0x80, 0x23, 0x45, 0x67,
        0x80, 0x23, 0x45, 0x67, 0x89, 0xab, 0xcd, 0xef,
        0x02, 0x80,
        0x76, 0x54, 0x32, 0x80,
        0xfe, 0xdc, 0xba, 0x98, 0x76, 0x54, 0x32, 0x80,
    };
    XdBinaryReader reader;
    uint8_t byte = 0;
    uint16_t word = 0;
    uint32_t dword = 0;
    uint64_t qword = 0;

    CHECK(xd_binary_reader_init(&reader, data, sizeof(data)));
    CHECK(xd_binary_reader_read_u8(&reader, &byte) && byte == 0xa5);
    check_binary_cursor(&reader, 1, sizeof(data) - 1);
    CHECK(xd_binary_reader_read_u16_be(&reader, &word) && word == 0x8001);
    check_binary_cursor(&reader, 3, sizeof(data) - 3);
    CHECK(xd_binary_reader_read_u32_be(&reader, &dword) && dword == UINT32_C(0x80234567));
    check_binary_cursor(&reader, 7, sizeof(data) - 7);
    CHECK(xd_binary_reader_read_u64_be(&reader, &qword) && qword == UINT64_C(0x8023456789abcdef));
    check_binary_cursor(&reader, 15, sizeof(data) - 15);
    CHECK(xd_binary_reader_read_u16_le(&reader, &word) && word == 0x8002);
    check_binary_cursor(&reader, 17, sizeof(data) - 17);
    CHECK(xd_binary_reader_read_u32_le(&reader, &dword) && dword == UINT32_C(0x80325476));
    check_binary_cursor(&reader, 21, sizeof(data) - 21);
    CHECK(xd_binary_reader_read_u64_le(&reader, &qword) && qword == UINT64_C(0x8032547698badcfe));
    check_binary_cursor(&reader, sizeof(data), 0);
    CHECK(!xd_binary_reader_read_u8(&reader, &byte) && byte == 0xa5);
    check_binary_cursor(&reader, sizeof(data), 0);
}

static void check_binary_uniform_values(uint8_t fill, uint64_t expected)
{
    unsigned char data[29];
    memset(data, fill, sizeof(data));
    XdBinaryReader reader;
    uint8_t byte = (uint8_t)~expected;
    uint16_t word = (uint16_t)~expected;
    uint32_t dword = (uint32_t)~expected;
    uint64_t qword = ~expected;

    CHECK(xd_binary_reader_init(&reader, data, sizeof(data)));
    CHECK(xd_binary_reader_read_u8(&reader, &byte) && byte == (uint8_t)expected);
    CHECK(xd_binary_reader_read_u16_be(&reader, &word) && word == (uint16_t)expected);
    CHECK(xd_binary_reader_read_u32_be(&reader, &dword) && dword == (uint32_t)expected);
    CHECK(xd_binary_reader_read_u64_be(&reader, &qword) && qword == expected);
    CHECK(xd_binary_reader_read_u16_le(&reader, &word) && word == (uint16_t)expected);
    CHECK(xd_binary_reader_read_u32_le(&reader, &dword) && dword == (uint32_t)expected);
    CHECK(xd_binary_reader_read_u64_le(&reader, &qword) && qword == expected);
    check_binary_cursor(&reader, sizeof(data), 0);
}

static void test_binary_truncated_reads(void)
{
    const unsigned char data[9] = {0};
    XdBinaryReader reader;
    CHECK(xd_binary_reader_init(&reader, data, sizeof(data)));

    for (size_t available = 0; available < sizeof(uint64_t); ++available) {
        const size_t start = sizeof(data) - available;
        uint8_t byte = UINT8_MAX;
        uint16_t word = UINT16_MAX;
        uint32_t dword = UINT32_MAX;
        uint64_t qword = UINT64_MAX;

        CHECK(xd_binary_reader_seek(&reader, start));
        if (available < sizeof(byte)) {
            CHECK(!xd_binary_reader_read_u8(&reader, &byte) && byte == UINT8_MAX);
            check_binary_cursor(&reader, start, available);
        }
        if (available < sizeof(word)) {
            CHECK(!xd_binary_reader_read_u16_be(&reader, &word) && word == UINT16_MAX);
            check_binary_cursor(&reader, start, available);
            CHECK(!xd_binary_reader_read_u16_le(&reader, &word) && word == UINT16_MAX);
            check_binary_cursor(&reader, start, available);
        }
        if (available < sizeof(dword)) {
            CHECK(!xd_binary_reader_read_u32_be(&reader, &dword) && dword == UINT32_MAX);
            check_binary_cursor(&reader, start, available);
            CHECK(!xd_binary_reader_read_u32_le(&reader, &dword) && dword == UINT32_MAX);
            check_binary_cursor(&reader, start, available);
        }
        CHECK(!xd_binary_reader_read_u64_be(&reader, &qword) && qword == UINT64_MAX);
        check_binary_cursor(&reader, start, available);
        CHECK(!xd_binary_reader_read_u64_le(&reader, &qword) && qword == UINT64_MAX);
        check_binary_cursor(&reader, start, available);
    }
}

static void test_binary_navigation(void)
{
    const unsigned char data[] = {0x12, 0x34, 0x56};
    XdBinaryReader reader;
    CHECK(xd_binary_reader_init(&reader, data, sizeof(data)));
    CHECK(xd_binary_reader_seek(&reader, 1));
    CHECK(!xd_binary_reader_seek(&reader, SIZE_MAX));
    CHECK(!xd_binary_reader_skip(&reader, SIZE_MAX));
    CHECK(!xd_binary_reader_skip(&reader, sizeof(data)));
    check_binary_cursor(&reader, 1, 2);
    CHECK(xd_binary_reader_skip(&reader, 2));
    check_binary_cursor(&reader, sizeof(data), 0);
    CHECK(xd_binary_reader_skip(&reader, 0));
    CHECK(!xd_binary_reader_seek(&reader, sizeof(data) + 1));
    check_binary_cursor(&reader, sizeof(data), 0);
    CHECK(xd_binary_reader_seek(&reader, 0));
    check_binary_cursor(&reader, 0, sizeof(data));
}

static void test_binary_copy(void)
{
    const unsigned char input[] = {0x12, 0x34, 0x56, 0x78};
    const unsigned char initial[] = {0xcc, 0xdd, 0xee, 0xff};
    const unsigned char expected[] = {0x34, 0x56, 0x78, 0xff};
    unsigned char dest[sizeof(initial)];
    memcpy(dest, initial, sizeof(dest));
    XdBinaryReader reader;
    CHECK(xd_binary_reader_init(&reader, input, sizeof(input)));
    CHECK(xd_binary_reader_skip(&reader, 1));

    CHECK(!xd_binary_reader_copy(&reader, dest, 2, 3));
    CHECK(memcmp(dest, initial, sizeof(dest)) == 0);
    check_binary_cursor(&reader, 1, 3);
    CHECK(!xd_binary_reader_copy(&reader, dest, sizeof(dest), sizeof(dest)));
    CHECK(memcmp(dest, initial, sizeof(dest)) == 0);
    check_binary_cursor(&reader, 1, 3);
    CHECK(!xd_binary_reader_copy(&reader, dest, sizeof(dest), SIZE_MAX));
    CHECK(memcmp(dest, initial, sizeof(dest)) == 0);
    CHECK(xd_binary_reader_copy(&reader, dest, sizeof(dest), 0));
    CHECK(memcmp(dest, initial, sizeof(dest)) == 0);
    check_binary_cursor(&reader, 1, 3);

    CHECK(xd_binary_reader_copy(&reader, dest, 3, 3));
    CHECK(memcmp(dest, expected, sizeof(dest)) == 0);
    check_binary_cursor(&reader, sizeof(input), 0);
    CHECK(xd_binary_reader_copy(&reader, NULL, 0, 0));
    check_binary_cursor(&reader, sizeof(input), 0);
}

static void test_binary_null_pointers(void)
{
    const unsigned char input[8] = {0};
    XdBinaryReader reader;
    size_t count = SIZE_MAX;
    uint8_t byte = UINT8_MAX;

    CHECK(!xd_binary_reader_position(NULL, &count) && count == SIZE_MAX);
    CHECK(!xd_binary_reader_remaining(NULL, &count) && count == SIZE_MAX);
    CHECK(!xd_binary_reader_seek(NULL, 0));
    CHECK(!xd_binary_reader_skip(NULL, 0));
    CHECK(!xd_binary_reader_read_u8(NULL, &byte) && byte == UINT8_MAX);
    CHECK(!xd_binary_reader_copy(NULL, &byte, sizeof(byte), 1) && byte == UINT8_MAX);
    CHECK(!xd_binary_reader_copy(NULL, NULL, 0, 0));

    CHECK(xd_binary_reader_init(&reader, input, sizeof(input)));
    CHECK(!xd_binary_reader_position(&reader, NULL));
    CHECK(!xd_binary_reader_remaining(&reader, NULL));
    CHECK(!xd_binary_reader_read_u8(&reader, NULL));
    CHECK(!xd_binary_reader_read_u16_be(&reader, NULL));
    CHECK(!xd_binary_reader_read_u32_be(&reader, NULL));
    CHECK(!xd_binary_reader_read_u64_be(&reader, NULL));
    CHECK(!xd_binary_reader_read_u16_le(&reader, NULL));
    CHECK(!xd_binary_reader_read_u32_le(&reader, NULL));
    CHECK(!xd_binary_reader_read_u64_le(&reader, NULL));
    CHECK(!xd_binary_reader_copy(&reader, NULL, 1, 1));
    check_binary_cursor(&reader, 0, sizeof(input));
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
    test_binary_initialization();
    test_binary_empty();
    test_binary_consecutive_reads();
    check_binary_uniform_values(0, 0);
    check_binary_uniform_values(UINT8_MAX, UINT64_MAX);
    test_binary_truncated_reads();
    test_binary_navigation();
    test_binary_copy();
    test_binary_null_pointers();

    printf("core tests: %d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
