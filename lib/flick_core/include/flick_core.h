/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief Flick input logic: key tables, direction detection and kana conversion.
 *
 * Plain C99 with no dependency on LVGL or any OS, so it can be unit tested on
 * the host and reused on any MCU. All text is UTF-8.
 */
#ifndef FLICK_CORE_H
#define FLICK_CORE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Flick direction. Also used as the index into flick_key_t::out. */
typedef enum {
    FLICK_C = 0, /**< Tap (center). */
    FLICK_L,     /**< Left. */
    FLICK_U,     /**< Up. */
    FLICK_R,     /**< Right. */
    FLICK_D,     /**< Down. */
    FLICK_DIR_COUNT
} flick_dir_t;

/** One flick key: the character produced for each direction. */
typedef struct {
    /** UTF-8 output per flick_dir_t; NULL means the direction is unassigned. */
    const char *out[FLICK_DIR_COUNT];
} flick_key_t;

enum {
    FLICK_KANA_KEY_COUNT = 11,
    FLICK_NUM_KEY_COUNT = 12,
    FLICK_QWERTY_KEY_COUNT = 27,
};

/** Kana keys: あかさたなはまやらわ and 、。 */
extern const flick_key_t flick_kana_keys[FLICK_KANA_KEY_COUNT];

/** Numeric keys: 1-9, 0, ()[] and .,: (0 and the symbol keys give symbols when flicked). */
extern const flick_key_t flick_num_keys[FLICK_NUM_KEY_COUNT];
enum { FLICK_NUM_0 = 9, FLICK_NUM_PAREN = 10, FLICK_NUM_PUNCT = 11 };

/**
 * @brief QWERTY keys in "qwertyuiopasdfghjklzxcvbnm" order plus a punctuation key.
 *
 * Flicking up on the top row gives the digits 1-0.
 */
extern const flick_key_t flick_qwerty_keys[FLICK_QWERTY_KEY_COUNT];
enum { FLICK_QWERTY_PUNCT = 26 };

/**
 * @brief Detects the flick direction from the movement since the press.
 *
 * @param dx        Horizontal movement in pixels (positive is right).
 * @param dy        Vertical movement in pixels (positive is down).
 * @param threshold Minimum distance in pixels to count as a flick.
 *
 * @return FLICK_C if the distance is below threshold, otherwise the direction of
 *         the larger component.
 */
flick_dir_t flick_detect(int dx, int dy, int threshold);

/**
 * @brief Returns the next form for the ゛゜小 key.
 *
 * Cycles through the dakuten, handakuten and small forms, for example
 * か→が→か, は→ば→ぱ→は and つ→っ→づ→つ. Works for hiragana and katakana.
 *
 * @param cp Code point of the character before the cursor.
 *
 * @return The next code point in the cycle, or 0 if cp has no other form.
 */
uint32_t kana_cycle(uint32_t cp);

/**
 * @brief Converts hiragana to katakana.
 *
 * @param cp Code point to convert.
 *
 * @return The katakana code point, or cp unchanged if it is not hiragana.
 */
uint32_t kana_to_katakana(uint32_t cp);

/**
 * @brief Converts an ASCII lowercase letter to uppercase.
 *
 * @param cp Code point to convert.
 *
 * @return The uppercase letter, or cp unchanged if it is not 'a'-'z'.
 */
uint32_t ascii_to_upper(uint32_t cp);

/**
 * @brief Decodes one UTF-8 character.
 *
 * @param s        Pointer to the first byte of the character.
 * @param[out] len Receives the number of bytes consumed. An invalid byte counts as 1.
 *
 * @return The code point, or U+FFFD for an invalid sequence.
 */
uint32_t utf8_decode(const char *s, size_t *len);

/**
 * @brief Encodes one code point as UTF-8.
 *
 * @param cp  Code point to encode.
 * @param out Buffer of at least 5 bytes. The result is NUL-terminated.
 *
 * @return The number of bytes written, excluding the NUL.
 */
size_t utf8_encode(uint32_t cp, char out[5]);

/**
 * @brief Finds the byte offset of a character in a UTF-8 string.
 *
 * @param s          NUL-terminated UTF-8 string.
 * @param char_index Index of the character, counted in characters.
 *
 * @return The byte offset, or strlen(s) if char_index is past the end.
 */
size_t utf8_offset(const char *s, size_t char_index);

#ifdef __cplusplus
}
#endif

#endif
