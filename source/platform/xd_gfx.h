/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
/*
 * xd_gfx.h — Graphics backend interface (GRAPHICS / PLATFORM).
 *
 * The 3DS implementation (source/platform/3ds/gfx_3ds.c) uses citro3d.
 * The interface is deliberately small for the first milestone; it will grow
 * into a renderer abstraction (meshes, textures, materials) once the asset
 * pipeline exists.
 */
#ifndef XD_GFX_H
#define XD_GFX_H

#include <stdbool.h>
#include <stdint.h>

#include "core/xd_test_scene.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct XdGpuStats {
    float drawing_ms;     /* C3D_GetDrawingTime(): elapsed from queue start to completion callback */
    float processing_ms;  /* citro3d C3D_GetProcessingTime(): elapsed command build time */
    float cmdbuf_usage;   /* citro3d C3D_GetCmdBufUsage(): 0..1 */
    uint32_t triangles;   /* triangles submitted in the last frame */
    uint32_t draw_calls;  /* draw calls in the last frame */
} XdGpuStats;

/* Initializes the GPU, the top-screen render target and the shader. */
bool xd_gfx_init(void);
void xd_gfx_shutdown(void);

/* Renders one frame on the top screen, with display sync and GPU queue waits. */
void xd_gfx_render_test_scene(const XdTestScene *scene);

void xd_gfx_get_stats(XdGpuStats *out);

#ifdef __cplusplus
}
#endif

#endif /* XD_GFX_H */
