/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief Flick keyboard UI built on LVGL.
 *
 * Depends only on LVGL and flick_core. The UI fills a parent object with a
 * text area and a keyboard. Layout (A/B) and input mode (kana, numeric,
 * QWERTY) can be switched at runtime from on-screen keys or from this API.
 */
#ifndef FLICK_UI_H
#define FLICK_UI_H

#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Screen layout. */
typedef enum {
    FLICK_LAYOUT_A = 0, /**< Text area on top, keyboard at the bottom. */
    FLICK_LAYOUT_B,     /**< Text area on the left, keyboard on the right. */
} flick_layout_t;

/** Input mode. */
typedef enum {
    FLICK_MODE_KANA = 0, /**< Kana flick keyboard. */
    FLICK_MODE_NUM,      /**< C: numeric keypad. */
    FLICK_MODE_QWERTY,   /**< D: QWERTY, always shown in layout A. */
    FLICK_MODE_COUNT
} flick_mode_t;

/** Settings for flick_ui_create(). */
typedef struct {
    const lv_font_t *font;       /**< Keys and text; must contain kana. */
    const lv_font_t *font_big;   /**< Flick guide. */
    const lv_font_t *font_small; /**< Key labels that do not fit; may be NULL. */
    flick_layout_t layout;       /**< Initial layout. */
    flick_mode_t mode;           /**< Initial input mode. */
    int threshold;               /**< Flick distance threshold in pixels; 0 uses 15. */
} flick_ui_config_t;

/**
 * @brief Builds the UI inside a parent object.
 *
 * Only one instance is supported.
 *
 * @param parent Object to fill, usually the active screen.
 * @param cfg    Fonts and initial settings. Copied; the fonts must stay valid.
 */
void flick_ui_create(lv_obj_t *parent, const flick_ui_config_t *cfg);

/**
 * @brief Sets the layout chosen by the user and rebuilds the keyboard.
 *
 * In QWERTY mode the keyboard stays in layout A; the chosen layout is used
 * again after switching to another mode.
 *
 * @param layout Layout to use.
 */
void flick_ui_set_layout(flick_layout_t layout);

/**
 * @brief Returns the layout chosen by the user.
 *
 * @return The chosen layout, which may differ from the one shown in QWERTY mode.
 */
flick_layout_t flick_ui_get_layout(void);

/**
 * @brief Returns the layout actually shown.
 *
 * @return FLICK_LAYOUT_A in QWERTY mode, otherwise the chosen layout.
 */
flick_layout_t flick_ui_get_effective_layout(void);

/**
 * @brief Switches the input mode and rebuilds the keyboard.
 *
 * @param mode Input mode to use. Shift is released.
 */
void flick_ui_set_mode(flick_mode_t mode);

/**
 * @brief Returns the current input mode.
 *
 * @return The current input mode.
 */
flick_mode_t flick_ui_get_mode(void);

/**
 * @brief Sets the flick distance threshold.
 *
 * @param px Minimum movement in pixels for a flick; shorter moves are taps.
 */
void flick_ui_set_threshold(int px);

/**
 * @brief Returns the text area that receives the input.
 *
 * @return The LVGL text area object.
 */
lv_obj_t *flick_ui_get_textarea(void);

#ifdef __cplusplus
}
#endif

#endif
