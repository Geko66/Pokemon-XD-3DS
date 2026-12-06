/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
#include "core/xd_test_scene.h"

#define XD_TWO_PI 6.28318530717958647692f

/* Rates per vsync unit (1/60 s). */
#define AUTO_ROTATE_Y_PER_FRAME 0.020f
#define AUTO_ROTATE_X_PER_FRAME 0.011f
#define MANUAL_ROTATE_PER_FRAME 0.050f
#define ZOOM_PER_FRAME 0.050f

static float wrap_angle(float a)
{
    while (a >= XD_TWO_PI) {
        a -= XD_TWO_PI;
    }
    while (a < 0.0f) {
        a += XD_TWO_PI;
    }
    return a;
}

void xd_test_scene_init(XdTestScene *scene)
{
    scene->angle_x = 0.35f;
    scene->angle_y = 0.0f;
    scene->distance = 3.0f;
    scene->auto_rotate = true;
    scene->cube_count = 1;
}

void xd_test_scene_update(XdTestScene *scene, const XdPadState *pad, float dt_vsync)
{
    if (pad->pressed & XD_PAD_A) {
        scene->auto_rotate = !scene->auto_rotate;
    }
    if (pad->pressed & XD_PAD_B) {
        xd_test_scene_init(scene);
    }
    if ((pad->pressed & XD_PAD_DPAD_UP) && scene->cube_count < XD_TEST_SCENE_MAX_CUBES) {
        scene->cube_count *= 2u;
        if (scene->cube_count > XD_TEST_SCENE_MAX_CUBES) {
            scene->cube_count = XD_TEST_SCENE_MAX_CUBES;
        }
    }
    if ((pad->pressed & XD_PAD_DPAD_DOWN) && scene->cube_count > 1u) {
        scene->cube_count /= 2u;
    }

    if (scene->auto_rotate) {
        scene->angle_y += AUTO_ROTATE_Y_PER_FRAME * dt_vsync;
        scene->angle_x += AUTO_ROTATE_X_PER_FRAME * dt_vsync;
    }
    scene->angle_y += pad->stick_x * MANUAL_ROTATE_PER_FRAME * dt_vsync;
    scene->angle_x -= pad->stick_y * MANUAL_ROTATE_PER_FRAME * dt_vsync;
    scene->angle_x = wrap_angle(scene->angle_x);
    scene->angle_y = wrap_angle(scene->angle_y);

    if (pad->held & XD_PAD_L) {
        scene->distance += ZOOM_PER_FRAME * dt_vsync;
    }
    if (pad->held & XD_PAD_R) {
        scene->distance -= ZOOM_PER_FRAME * dt_vsync;
    }
    if (scene->distance < XD_TEST_SCENE_MIN_DISTANCE) {
        scene->distance = XD_TEST_SCENE_MIN_DISTANCE;
    }
    if (scene->distance > XD_TEST_SCENE_MAX_DISTANCE) {
        scene->distance = XD_TEST_SCENE_MAX_DISTANCE;
    }
}
