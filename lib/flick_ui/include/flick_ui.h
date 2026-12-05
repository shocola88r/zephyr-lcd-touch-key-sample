/**
 * flick_ui: LVGL によるフリックキーボード UI（LVGL 以外に依存しない）
 */
#ifndef FLICK_UI_H
#define FLICK_UI_H

#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

/** 画面配置 */
typedef enum {
    FLICK_LAYOUT_A = 0, /**< テキスト上 / キーボード下 */
    FLICK_LAYOUT_B,     /**< テキスト左 / キーボード右 */
} flick_layout_t;

/** 入力モード */
typedef enum {
    FLICK_MODE_KANA = 0, /**< かなフリック */
    FLICK_MODE_NUM,      /**< C: 数字テンキー */
    FLICK_MODE_QWERTY,   /**< D: QWERTY（常に配置 A で表示） */
    FLICK_MODE_COUNT
} flick_mode_t;

typedef struct {
    const lv_font_t *font;       /**< キー・テキスト用（かなを含む） */
    const lv_font_t *font_big;   /**< フリックガイド用 */
    const lv_font_t *font_small; /**< 幅が足りないキーラベル用（NULL 可） */
    flick_layout_t layout;
    flick_mode_t mode;
    int threshold;               /**< フリック判定距離 [px] */
} flick_ui_config_t;

/** parent（通常はスクリーン）全体を使って UI を構築する */
void flick_ui_create(lv_obj_t *parent, const flick_ui_config_t *cfg);

/** 利用者が選んだ配置（QWERTY 中も保持され、他モードに戻ると復帰する） */
void flick_ui_set_layout(flick_layout_t layout);
flick_layout_t flick_ui_get_layout(void);
/** 実際に表示中の配置（QWERTY なら常に A） */
flick_layout_t flick_ui_get_effective_layout(void);

void flick_ui_set_mode(flick_mode_t mode);
flick_mode_t flick_ui_get_mode(void);

void flick_ui_set_threshold(int px);

lv_obj_t *flick_ui_get_textarea(void);

#ifdef __cplusplus
}
#endif

#endif
