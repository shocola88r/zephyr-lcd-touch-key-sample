/**
 * flick_ui: flick keyboard UI on LVGL (no other dependency)
 */
#ifndef FLICK_UI_H
#define FLICK_UI_H

#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Screen layout */
typedef enum {
    FLICK_LAYOUT_A = 0, /**< text on top, keyboard at the bottom */
    FLICK_LAYOUT_B,     /**< text on the left, keyboard on the right */
} flick_layout_t;

/** Input mode */
typedef enum {
    FLICK_MODE_KANA = 0, /**< kana flick */
    FLICK_MODE_NUM,      /**< C: numeric keypad */
    FLICK_MODE_QWERTY,   /**< D: QWERTY (always shown in layout A) */
    FLICK_MODE_COUNT
} flick_mode_t;

typedef struct {
    const lv_font_t *font;       /**< keys and text (must contain kana) */
    const lv_font_t *font_big;   /**< flick guide */
    const lv_font_t *font_small; /**< key labels that do not fit (may be NULL) */
    flick_layout_t layout;
    flick_mode_t mode;
    int threshold;               /**< flick distance threshold [px] */
} flick_ui_config_t;

/** Build the UI filling parent (usually the screen) */
void flick_ui_create(lv_obj_t *parent, const flick_ui_config_t *cfg);

/** Layout chosen by the user (kept while in QWERTY and restored afterwards) */
void flick_ui_set_layout(flick_layout_t layout);
flick_layout_t flick_ui_get_layout(void);
/** Layout actually shown (always A in QWERTY) */
flick_layout_t flick_ui_get_effective_layout(void);

void flick_ui_set_mode(flick_mode_t mode);
flick_mode_t flick_ui_get_mode(void);

void flick_ui_set_threshold(int px);

lv_obj_t *flick_ui_get_textarea(void);

#ifdef __cplusplus
}
#endif

#endif
