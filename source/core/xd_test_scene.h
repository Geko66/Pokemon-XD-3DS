/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
/*
 * xd_test_scene.h — State and update logic of the 3D test scene (CORE).
 *
 * This is NOT game content: it is a diagnostic scene (a rotating cube) used
 * to validate the render path, input and timing on Old 3DS and New 3DS.
 * Logic lives here; drawing lives in the graphics backend.
 */
#ifndef XD_CORE_TEST_SCENE_H
#define XD_CORE_TEST_SCENE_H

#include <stdbool.h>
#include <stdint.h>

#include "core/xd_input.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct XdTestScene {
    float angle_x;        /* radians */
    float angle_y;        /* radians */
    float distance;       /* camera distance from the cube centre */
    bool auto_rotate;
    uint32_t cube_count;  /* cubes drawn per frame (GPU load test) */
} XdTestScene;

#define XD_TEST_SCENE_MIN_DISTANCE 1.5f
#define XD_TEST_SCENE_MAX_DISTANCE 8.0f
#define XD_TEST_SCENE_MAX_CUBES 64u

void xd_test_scene_init(XdTestScene *scene);

/*
 * Advances the scene by dt_vsync (1.0 == one 60 Hz frame).
 *   A          toggles auto-rotation
 *   B          resets the view
 *   stick      rotates manually
 *   L / R      zoom out / in
 *   D-pad up/down  more / fewer cubes (GPU load test)
 */
void xd_test_scene_update(XdTestScene *scene, const XdPadState *pad, float dt_vsync);

#ifdef __cplusplus
}
#endif

#endif /* XD_CORE_TEST_SCENE_H */
