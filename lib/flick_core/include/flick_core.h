/**
 * flick_core: フリック入力のロジック部分（純粋な C99 / LVGL・OS 非依存）
 */
#ifndef FLICK_CORE_H
#define FLICK_CORE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** フリック方向。テーブルの添字としても使う */
typedef enum {
    FLICK_C = 0, /**< タップ（中央） */
    FLICK_L,
    FLICK_U,
    FLICK_R,
    FLICK_D,
    FLICK_DIR_COUNT
} flick_dir_t;

/** 1 つのフリックキー: 方向ごとの出力文字（UTF-8, NULL は割り当てなし） */
typedef struct {
    const char *out[FLICK_DIR_COUNT];
} flick_key_t;

enum {
    FLICK_KANA_KEY_COUNT = 11,
    FLICK_NUM_KEY_COUNT = 12,
    FLICK_QWERTY_KEY_COUNT = 27,
};

/** かな: あかさたなはまやらわ + 、。 */
extern const flick_key_t flick_kana_keys[FLICK_KANA_KEY_COUNT];

/** 数字: 1〜9, 0, ()[], .,: （0 と記号キーはフリックで記号） */
extern const flick_key_t flick_num_keys[FLICK_NUM_KEY_COUNT];
enum { FLICK_NUM_0 = 9, FLICK_NUM_PAREN = 10, FLICK_NUM_PUNCT = 11 };

/** QWERTY: "qwertyuiopasdfghjklzxcvbnm" の順 + 句読点キー。最上段は上フリックで数字 */
extern const flick_key_t flick_qwerty_keys[FLICK_QWERTY_KEY_COUNT];
enum { FLICK_QWERTY_PUNCT = 26 };

/** ASCII 英小文字 → 大文字（対象外はそのまま） */
uint32_t ascii_to_upper(uint32_t cp);

/**
 * 押下点からの移動量で方向を判定する。
 * 移動距離が threshold 未満なら FLICK_C。
 * 座標系は画面座標（y は下向きが正）。
 */
flick_dir_t flick_detect(int dx, int dy, int threshold);

/** ゛゜小 キー: 次の形を返す（か→が→か、は→ば→ぱ→は、つ→っ→づ→つ…）。対象外なら 0 */
uint32_t kana_cycle(uint32_t cp);

/** ひらがな → カタカナ（対象外はそのまま返す） */
uint32_t kana_to_katakana(uint32_t cp);

/** UTF-8 1 文字をデコード。*len にバイト数を返す（不正バイトは 1 バイト扱いで U+FFFD） */
uint32_t utf8_decode(const char *s, size_t *len);

/** UTF-8 エンコード。out は 5 バイト以上、NUL 終端する。戻り値はバイト数 */
size_t utf8_encode(uint32_t cp, char out[5]);

/** 文字列中の char_index 番目の文字のバイトオフセット（末尾を超えたら strlen） */
size_t utf8_offset(const char *s, size_t char_index);

#ifdef __cplusplus
}
#endif

#endif
