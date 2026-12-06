/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
/*
 * xd_ui.h — Debug UI interface (UI / PLATFORM).
 *
 * First milestone: a text console on the bottom screen that shows hardware
 * profile, input, frame timing, GPU timing and memory. It is a diagnostic
 * HUD, not the game's menu system.
 */
#ifndef XD_UI_H
#define XD_UI_H

#include <stdint.h>

#include "core/xd_input.h"
#include "core/xd_profiler.h"
#include "core/xd_test_scene.h"
#include "platform/xd_gfx.h"
#include "platform/xd_platform.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct XdDebugInfo {
    const XdHwInfo *hw;
    const XdPadState *pad;
    const XdFrameSummary *frames;
    const XdGpuStats *gpu;
    const XdMemStats *mem;
    const XdProfiler *prof;
    const XdTestScene *scene;
    float dt_vsync;
} XdDebugInfo;

/* Must be called after xd_gfx_init (needs the screens initialized). */
void xd_ui_init(void);

/* Redraws the bottom-screen console. Call at a low rate (text output is slow). */
void xd_ui_draw_debug(const XdDebugInfo *info);

#ifdef __cplusplus
}
#endif

#endif /* XD_UI_H */
