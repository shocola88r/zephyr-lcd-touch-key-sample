/**
 * flick_core: flick input logic (plain C99, no dependency on LVGL or any OS)
 */
#ifndef FLICK_CORE_H
#define FLICK_CORE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Flick direction. Also used as a table index. */
typedef enum {
    FLICK_C = 0, /**< tap (center) */
    FLICK_L,
    FLICK_U,
    FLICK_R,
    FLICK_D,
    FLICK_DIR_COUNT
} flick_dir_t;

/** One flick key: the output per direction (UTF-8, NULL = unassigned) */
typedef struct {
    const char *out[FLICK_DIR_COUNT];
} flick_key_t;

enum {
    FLICK_KANA_KEY_COUNT = 11,
    FLICK_NUM_KEY_COUNT = 12,
    FLICK_QWERTY_KEY_COUNT = 27,
};

/** Kana: あかさたなはまやらわ + 、。 */
extern const flick_key_t flick_kana_keys[FLICK_KANA_KEY_COUNT];

/** Numeric: 1-9, 0, ()[], .,: (0 and the symbol keys give symbols when flicked) */
extern const flick_key_t flick_num_keys[FLICK_NUM_KEY_COUNT];
enum { FLICK_NUM_0 = 9, FLICK_NUM_PAREN = 10, FLICK_NUM_PUNCT = 11 };

/** QWERTY: "qwertyuiopasdfghjklzxcvbnm" + a punctuation key. Flick up on the top row for digits. */
extern const flick_key_t flick_qwerty_keys[FLICK_QWERTY_KEY_COUNT];
enum { FLICK_QWERTY_PUNCT = 26 };

/** ASCII lowercase -> uppercase (anything else is returned unchanged) */
uint32_t ascii_to_upper(uint32_t cp);

/**
 * Detect the direction from the movement since the press.
 * Returns FLICK_C when the distance is below threshold.
 * Screen coordinates (y grows downwards).
 */
flick_dir_t flick_detect(int dx, int dy, int threshold);

/** ゛゜小 key: the next form (か→が→か, は→ば→ぱ→は, つ→っ→づ→つ, ...), or 0 if none */
uint32_t kana_cycle(uint32_t cp);

/** Hiragana -> katakana (anything else is returned unchanged) */
uint32_t kana_to_katakana(uint32_t cp);

/** Decode one UTF-8 character; *len gets its byte length (an invalid byte counts as 1 byte, U+FFFD) */
uint32_t utf8_decode(const char *s, size_t *len);

/** UTF-8 encode into out (at least 5 bytes, NUL-terminated). Returns the byte count. */
size_t utf8_encode(uint32_t cp, char out[5]);

/** Byte offset of character char_index in s (strlen if past the end) */
size_t utf8_offset(const char *s, size_t char_index);

#ifdef __cplusplus
}
#endif

#endif
