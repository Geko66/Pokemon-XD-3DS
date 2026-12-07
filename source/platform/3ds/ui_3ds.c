/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
/*
 * ui_3ds.c — Bottom-screen debug console (libctru console).
 *
 * The libctru console renders text in software into the bottom framebuffer;
 * it coexists with citro3d drawing the top screen. Text output costs CPU, so
 * main.c only redraws it a few times per second.
 */
#include <3ds.h>
#include <stdio.h>

#include "platform/xd_ui.h"

static PrintConsole s_console;

void xd_ui_init(void)
{
    consoleInit(GFX_BOTTOM, &s_console);
    consoleSelect(&s_console);
    consoleClear();
}

static void print_buttons(uint32_t held)
{
    static const struct { uint32_t bit; const char *name; } k_names[] = {
        {XD_PAD_A, "A"}, {XD_PAD_B, "B"}, {XD_PAD_X, "X"}, {XD_PAD_Y, "Y"},
        {XD_PAD_Z, "Z"}, {XD_PAD_L, "L"}, {XD_PAD_R, "R"}, {XD_PAD_START, "ST"},
        {XD_PAD_DPAD_UP, "Up"}, {XD_PAD_DPAD_DOWN, "Dn"}, {XD_PAD_DPAD_LEFT, "Lt"},
        {XD_PAD_DPAD_RIGHT, "Rt"}, {XD_PAD_PORT_MENU, "SEL"},
    };
    for (size_t i = 0; i < sizeof(k_names) / sizeof(k_names[0]); ++i) {
        if (held & k_names[i].bit) {
            printf("%s ", k_names[i].name);
        }
    }
}

static unsigned kib(uint32_t bytes)
{
    return (unsigned)(bytes / 1024u);
}

void xd_ui_draw_debug(const XdDebugInfo *info)
{
    /* Home the cursor and overwrite; "\x1b[K" clears the rest of each line. */
    printf("\x1b[1;1H");
    printf("XD-3DS prototype (milestone 0)\x1b[K\n");
    printf("--------------------------------------\x1b[K\n");
    printf("Hardware : %s%s\x1b[K\n", xd_platform_profile_name(info->hw->profile),
           info->hw->speedup_enabled ? " (804MHz+L2 on)" : "");
    printf("CPU nom. : %lu Hz\x1b[K\n", (unsigned long)info->hw->nominal_cpu_hz);
    printf("\x1b[K\n");

    printf("Frame    : avg %5.2f ms  (%4.1f fps)\x1b[K\n",
           info->frames->avg_us / 1000.0f, info->frames->fps);
    printf("           min %5.2f  max %5.2f ms\x1b[K\n",
           info->frames->min_us / 1000.0f, info->frames->max_us / 1000.0f);
    printf("dt vsync : %4.2f\x1b[K\n", info->dt_vsync);
    for (uint32_t i = 0; i < info->prof->section_count; ++i) {
        const XdProfSection *s = &info->prof->sections[i];
        printf("Elapsed %-6s: %5.2f ms\x1b[K\n", s->name, s->avg_us / 1000.0f);
    }
    printf("GPU %5.2f ms  Cmd build %5.2f ms\x1b[K\n",
           info->gpu->drawing_ms, info->gpu->processing_ms);
    printf("Cmdbuf   : %3.0f%%  %lu tris %lu calls\x1b[K\n", info->gpu->cmdbuf_usage * 100.0f,
           (unsigned long)info->gpu->triangles, (unsigned long)info->gpu->draw_calls);
    printf("\x1b[K\n");

    printf("App mem  : %u / %u KiB used\x1b[K\n", kib(info->mem->app_region_used),
           kib(info->mem->app_region_size));
    printf("Linear   : %u KiB free\x1b[K\n", kib(info->mem->linear_free));
    printf("VRAM     : %u KiB free\x1b[K\n", kib(info->mem->vram_free));
    printf("Heap use : %u KiB\x1b[K\n", kib(info->mem->heap_in_use));
    printf("\x1b[K\n");

    printf("Pad      : ");
    print_buttons(info->pad->held);
    printf("\x1b[K\n");
    printf("Stick    : %+5.2f %+5.2f\x1b[K\n", info->pad->stick_x, info->pad->stick_y);
    if (info->pad->has_cstick) {
        printf("C-stick  : %+5.2f %+5.2f\x1b[K\n", info->pad->cstick_x, info->pad->cstick_y);
    } else {
        printf("C-stick  : n/a (Old 3DS)\x1b[K\n");
    }
    if (info->pad->touch_active) {
        printf("Touch    : %3u, %3u\x1b[K\n", info->pad->touch_x, info->pad->touch_y);
    } else {
        printf("Touch    : -\x1b[K\n");
    }
    printf("Cubes    : %lu  auto-rot %s\x1b[K\n", (unsigned long)info->scene->cube_count,
           info->scene->auto_rotate ? "on" : "off");
    printf("\x1b[K\n");
    printf("A rot  B reset  L/R zoom  Up/Dn cubes\x1b[K\n");
    printf("START+SELECT: exit\x1b[K");
}
