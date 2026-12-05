/**
 * ヘッドレス実行用ハーネス: メモリ上のディスプレイ (RGB565) と疑似ポインタで
 * flick_ui を動かす。UI テストとデモ GIF の録画で共有する。
 */
#ifndef HEADLESS_H
#define HEADLESS_H

#include "flick_ui.h"

#include <stdbool.h>
#include <stdint.h>

#define HL_W 320
#define HL_H 240

/** LVGL・ディスプレイ・ポインタ・フォントを初期化して flick_ui を作る */
void hl_init(flick_layout_t layout, flick_mode_t mode);

/** 指の動き: フリックの分割数・1 段の時間、押下/離した後の保持時間 */
void hl_set_motion(int steps, uint32_t step_ms, uint32_t hold_ms);

/** 5ms ごとに呼ばれるフック（録画用） */
void hl_set_frame_hook(void (*hook)(uint32_t now_ms));

/** 疑似時間を ms 進めながら LVGL を回す */
void hl_run(uint32_t ms);

/** ラベル文字列でキーを探してその中心を返す（見つからなければエラー計上） */
lv_point_t hl_key_center(const char *label);

void hl_press(lv_point_t p);
void hl_move_by(int dx, int dy);
void hl_release(void);
void hl_tap(const char *label);
void hl_flick(const char *label, int dx, int dy);

/** テキストエリアの内容 */
const char *hl_text(void);

/** 現在のポインタ位置。押下中なら true */
bool hl_pointer(lv_point_t *p);

/** フレームバッファの 1 画素を RGB888 で取得 */
void hl_pixel_rgb(int x, int y, uint8_t rgb[3]);

/** 画面を 24bit BMP で保存 */
bool hl_save_bmp(const char *path);

/** ハーネス内で検出したエラー数（キーが見つからない等） */
int hl_errors(void);

#endif
