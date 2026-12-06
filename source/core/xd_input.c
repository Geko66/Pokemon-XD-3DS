/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
#include "core/xd_input.h"

#include <math.h>

void xd_pad_update_edges(XdPadState *state, uint32_t previous_held)
{
    state->pressed = state->held & ~previous_held;
    state->released = previous_held & ~state->held;
}

void xd_stick_apply_dead_zone(float *x, float *y, float dead_zone)
{
    float magnitude = sqrtf((*x) * (*x) + (*y) * (*y));

    if (dead_zone < 0.0f) {
        dead_zone = 0.0f;
    }
    if (dead_zone >= 1.0f || magnitude <= dead_zone) {
        *x = 0.0f;
        *y = 0.0f;
        return;
    }

    float scaled = (magnitude - dead_zone) / (1.0f - dead_zone);
    if (scaled > 1.0f) {
        scaled = 1.0f;
    }
    *x = (*x / magnitude) * scaled;
    *y = (*y / magnitude) * scaled;
}
