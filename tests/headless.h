/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * Headless harness for flick_ui.
 *
 * Runs flick_ui on an in-memory RGB565 display with a fake pointer and a fake
 * clock. Shared by the UI test and the demo GIF recorder.
 */
#ifndef HEADLESS_H
#define HEADLESS_H

#include "flick_ui.h"

#include <stdbool.h>
#include <stdint.h>

#define HL_W 320
#define HL_H 240

/**
 * Sets up LVGL, the display, the pointer and the fonts, then creates flick_ui.
 *
 * Args:
 *   layout: Initial layout.
 *   mode: Initial input mode.
 */
void hl_init(flick_layout_t layout, flick_mode_t mode);

/**
 * Sets how the fake finger moves.
 *
 * Args:
 *   steps: Number of steps a flick is split into.
 *   step_ms: Time per step in milliseconds.
 *   hold_ms: Time to wait after each press and release in milliseconds.
 */
void hl_set_motion(int steps, uint32_t step_ms, uint32_t hold_ms);

/**
 * Registers a hook that runs after every 5 ms tick, for recording frames.
 *
 * Args:
 *   hook: Function called with the current fake time in milliseconds, or
 *     NULL to remove the hook.
 */
void hl_set_frame_hook(void (*hook)(uint32_t now_ms));

/**
 * Advances the fake clock while running LVGL.
 *
 * Args:
 *   ms: Time to advance in milliseconds, in 5 ms steps.
 */
void hl_run(uint32_t ms);

/**
 * Finds a key by its label.
 *
 * Args:
 *   label: Exact label text of the key.
 *
 * Returns:
 *   The center of the key in screen coordinates, or (-1, -1) if no key has
 *   that label. A missing key is counted in hl_errors().
 */
lv_point_t hl_key_center(const char *label);

/**
 * Presses the fake pointer and waits for the hold time.
 *
 * Args:
 *   p: Screen position to press.
 */
void hl_press(lv_point_t p);

/**
 * Moves the pressed pointer in hl_set_motion() steps.
 *
 * Args:
 *   dx: Horizontal movement in pixels.
 *   dy: Vertical movement in pixels.
 */
void hl_move_by(int dx, int dy);

/** Releases the pointer and waits for the hold time. */
void hl_release(void);

/**
 * Taps a key.
 *
 * Args:
 *   label: Exact label text of the key.
 */
void hl_tap(const char *label);

/**
 * Flicks a key: press, move, release.
 *
 * Args:
 *   label: Exact label text of the key.
 *   dx: Horizontal movement in pixels.
 *   dy: Vertical movement in pixels.
 */
void hl_flick(const char *label, int dx, int dy);

/**
 * Returns the contents of the text area.
 *
 * Returns:
 *   The text as UTF-8, owned by LVGL.
 */
const char *hl_text(void);

/**
 * Returns the fake pointer state.
 *
 * Args:
 *   p: Receives the current pointer position.
 *
 * Returns:
 *   True while the pointer is pressed.
 */
bool hl_pointer(lv_point_t *p);

/**
 * Reads one framebuffer pixel.
 *
 * Args:
 *   x: Column, 0 to HL_W - 1.
 *   y: Row, 0 to HL_H - 1.
 *   rgb: Receives the pixel as 8-bit R, G, B.
 */
void hl_pixel_rgb(int x, int y, uint8_t rgb[3]);

/**
 * Refreshes the screen and saves it as a 24-bit BMP.
 *
 * Args:
 *   path: Output file path.
 *
 * Returns:
 *   True on success.
 */
bool hl_save_bmp(const char *path);

/**
 * Returns the number of errors found by the harness.
 *
 * Returns:
 *   How many lookups failed, for example a key label that was not found.
 */
int hl_errors(void);

#endif
