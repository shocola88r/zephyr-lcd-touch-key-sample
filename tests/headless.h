/**
 * Headless harness: runs flick_ui on an in-memory display (RGB565) with a
 * fake pointer. Shared by the UI test and the demo GIF recorder.
 */
#ifndef HEADLESS_H
#define HEADLESS_H

#include "flick_ui.h"

#include <stdbool.h>
#include <stdint.h>

#define HL_W 320
#define HL_H 240

/** Set up LVGL, the display, the pointer and fonts, then create flick_ui */
void hl_init(flick_layout_t layout, flick_mode_t mode);

/** Finger motion: flick steps, time per step, hold time after press/release */
void hl_set_motion(int steps, uint32_t step_ms, uint32_t hold_ms);

/** Hook called every 5 ms (for recording) */
void hl_set_frame_hook(void (*hook)(uint32_t now_ms));

/** Advance the fake clock by ms while running LVGL */
void hl_run(uint32_t ms);

/** Find a key by its label and return its center (counts an error if missing) */
lv_point_t hl_key_center(const char *label);

void hl_press(lv_point_t p);
void hl_move_by(int dx, int dy);
void hl_release(void);
void hl_tap(const char *label);
void hl_flick(const char *label, int dx, int dy);

/** Contents of the text area */
const char *hl_text(void);

/** Current pointer position; returns true while pressed */
bool hl_pointer(lv_point_t *p);

/** Read one framebuffer pixel as RGB888 */
void hl_pixel_rgb(int x, int y, uint8_t rgb[3]);

/** Save the screen as a 24-bit BMP */
bool hl_save_bmp(const char *path);

/** Errors found by the harness (e.g. a key was not found) */
int hl_errors(void);

#endif
