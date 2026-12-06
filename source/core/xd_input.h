/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
/*
 * xd_input.h — Abstract controller state used by game-side code (CORE).
 *
 * The original game reads a GameCube controller (Dolphin SDK PADStatus):
 * A, B, X, Y, Z, L, R, START, D-pad, main stick and C-stick. Game code in
 * this port must only see this abstract pad; the 3DS input backend
 * (source/platform/3ds) translates HID state into it.
 *
 * This header must NOT include any libctru header.
 */
#ifndef XD_CORE_INPUT_H
#define XD_CORE_INPUT_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Buttons modelled on the GameCube pad, plus port-only buttons at the top. */
typedef enum XdPadButton {
    XD_PAD_A          = 1u << 0,
    XD_PAD_B          = 1u << 1,
    XD_PAD_X          = 1u << 2,
    XD_PAD_Y          = 1u << 3,
    XD_PAD_Z          = 1u << 4,
    XD_PAD_L          = 1u << 5,
    XD_PAD_R          = 1u << 6,
    XD_PAD_START      = 1u << 7,
    XD_PAD_DPAD_UP    = 1u << 8,
    XD_PAD_DPAD_DOWN  = 1u << 9,
    XD_PAD_DPAD_LEFT  = 1u << 10,
    XD_PAD_DPAD_RIGHT = 1u << 11,
    /* Port-only (no GameCube equivalent): opens port/debug menus. */
    XD_PAD_PORT_MENU  = 1u << 16
} XdPadButton;

typedef struct XdPadState {
    uint32_t held;      /* XdPadButton bitmask currently down */
    uint32_t pressed;   /* went down this frame */
    uint32_t released;  /* went up this frame */
    float stick_x;      /* main stick, [-1, 1], +x right */
    float stick_y;      /* main stick, [-1, 1], +y up */
    float cstick_x;     /* C-stick, [-1, 1]; 0 when the hardware has none */
    float cstick_y;
    bool touch_active;  /* bottom screen touched (port-only input) */
    uint16_t touch_x;   /* 0..319 */
    uint16_t touch_y;   /* 0..239 */
    bool has_cstick;    /* hardware reports a C-stick (New 3DS) */
} XdPadState;

/* Computes pressed/released from the previous frame's held mask. */
void xd_pad_update_edges(XdPadState *state, uint32_t previous_held);

/*
 * Radial dead zone: vectors shorter than dead_zone become (0,0); the rest are
 * rescaled so the output still spans [0, 1] in magnitude. Output is clamped to
 * the unit circle.
 */
void xd_stick_apply_dead_zone(float *x, float *y, float dead_zone);

#ifdef __cplusplus
}
#endif

#endif /* XD_CORE_INPUT_H */
