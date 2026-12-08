/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief Headless harness for flick_ui.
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
 * @brief Sets up LVGL, the display, the pointer and the fonts, then creates flick_ui.
 *
 * @param layout Initial layout.
 * @param mode   Initial input mode.
 */
void hl_init(flick_layout_t layout, flick_mode_t mode);

/**
 * @brief Sets how the fake finger moves.
 *
 * @param steps   Number of steps a flick is split into.
 * @param step_ms Time per step in milliseconds.
 * @param hold_ms Time to wait after each press and release in milliseconds.
 */
void hl_set_motion(int steps, uint32_t step_ms, uint32_t hold_ms);

/**
 * @brief Registers a hook that runs after every 5 ms tick, for recording frames.
 *
 * @param hook Function called with the current fake time in milliseconds, or
 *             NULL to remove the hook.
 */
void hl_set_frame_hook(void (*hook)(uint32_t now_ms));

/**
 * @brief Advances the fake clock while running LVGL.
 *
 * @param ms Time to advance in milliseconds, in 5 ms steps.
 */
void hl_run(uint32_t ms);

/**
 * @brief Finds a key by its label.
 *
 * @param label Exact label text of the key.
 *
 * @return The center of the key in screen coordinates, or (-1, -1) if no key has
 *         that label. A missing key is counted in hl_errors().
 */
lv_point_t hl_key_center(const char *label);

/**
 * @brief Presses the fake pointer and waits for the hold time.
 *
 * @param p Screen position to press.
 */
void hl_press(lv_point_t p);

/**
 * @brief Moves the pressed pointer in hl_set_motion() steps.
 *
 * @param dx Horizontal movement in pixels.
 * @param dy Vertical movement in pixels.
 */
void hl_move_by(int dx, int dy);

/**
 * @brief Releases the pointer and waits for the hold time.
 */
void hl_release(void);

/**
 * @brief Taps a key.
 *
 * @param label Exact label text of the key.
 */
void hl_tap(const char *label);

/**
 * @brief Flicks a key: press, move, release.
 *
 * @param label Exact label text of the key.
 * @param dx    Horizontal movement in pixels.
 * @param dy    Vertical movement in pixels.
 */
void hl_flick(const char *label, int dx, int dy);

/**
 * @brief Returns the contents of the text area.
 *
 * @return The text as UTF-8, owned by LVGL.
 */
const char *hl_text(void);

/**
 * @brief Returns the fake pointer state.
 *
 * @param[out] p Receives the current pointer position.
 *
 * @return True while the pointer is pressed.
 */
bool hl_pointer(lv_point_t *p);

/**
 * @brief Reads one framebuffer pixel.
 *
 * @param x        Column, 0 to HL_W - 1.
 * @param y        Row, 0 to HL_H - 1.
 * @param[out] rgb Receives the pixel as 8-bit R, G, B.
 */
void hl_pixel_rgb(int x, int y, uint8_t rgb[3]);

/**
 * @brief Refreshes the screen and saves it as a 24-bit BMP.
 *
 * @param path Output file path.
 *
 * @return True on success.
 */
bool hl_save_bmp(const char *path);

/**
 * @brief Returns the number of errors found by the harness.
 *
 * @return How many lookups failed, for example a key label that was not found.
 */
int hl_errors(void);

#endif
