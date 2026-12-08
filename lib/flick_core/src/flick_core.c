/*
 * SPDX-License-Identifier: Apache-2.0
 */

#include "flick_core.h"

#include <string.h>

/* Direction order: C, L, U, R, D */
const flick_key_t flick_kana_keys[FLICK_KANA_KEY_COUNT] = {
    {{"あ", "い", "う", "え", "お"}},
    {{"か", "き", "く", "け", "こ"}},
    {{"さ", "し", "す", "せ", "そ"}},
    {{"た", "ち", "つ", "て", "と"}},
    {{"な", "に", "ぬ", "ね", "の"}},
    {{"は", "ひ", "ふ", "へ", "ほ"}},
    {{"ま", "み", "む", "め", "も"}},
    {{"や", "「", "ゆ", "」", "よ"}},
    {{"ら", "り", "る", "れ", "ろ"}},
    {{"わ", "を", "ん", "ー", NULL}},
    {{"、", "。", "？", "！", "…"}},
};

flick_dir_t flick_detect(int dx, int dy, int threshold)
{
    long d2 = (long)dx * dx + (long)dy * dy;
    if (d2 < (long)threshold * threshold) {
        return FLICK_C;
    }
    int ax = dx < 0 ? -dx : dx;
    int ay = dy < 0 ? -dy : dy;
    if (ax >= ay) {
        return dx < 0 ? FLICK_L : FLICK_R;
    }
    return dy < 0 ? FLICK_U : FLICK_D;
}

/*
 * ゛゜小 cycles (hiragana). Each row steps to the next entry and wraps around.
 * Katakana uses the same table with +0x60.
 */
static const uint16_t cycles[][4] = {
    {0x3042, 0x3041},         /* あぁ */
    {0x3044, 0x3043},         /* いぃ */
    {0x3046, 0x3045, 0x3094}, /* うぅゔ */
    {0x3048, 0x3047},         /* えぇ */
    {0x304A, 0x3049},         /* おぉ */
    {0x304B, 0x304C},         /* かが */
    {0x304D, 0x304E},         /* きぎ */
    {0x304F, 0x3050},         /* くぐ */
    {0x3051, 0x3052},         /* けげ */
    {0x3053, 0x3054},         /* こご */
    {0x3055, 0x3056},         /* さざ */
    {0x3057, 0x3058},         /* しじ */
    {0x3059, 0x305A},         /* すず */
    {0x305B, 0x305C},         /* せぜ */
    {0x305D, 0x305E},         /* そぞ */
    {0x305F, 0x3060},         /* ただ */
    {0x3061, 0x3062},         /* ちぢ */
    {0x3064, 0x3063, 0x3065}, /* つっづ */
    {0x3066, 0x3067},         /* てで */
    {0x3068, 0x3069},         /* とど */
    {0x306F, 0x3070, 0x3071}, /* はばぱ */
    {0x3072, 0x3073, 0x3074}, /* ひびぴ */
    {0x3075, 0x3076, 0x3077}, /* ふぶぷ */
    {0x3078, 0x3079, 0x307A}, /* へべぺ */
    {0x307B, 0x307C, 0x307D}, /* ほぼぽ */
    {0x3084, 0x3083},         /* やゃ */
    {0x3086, 0x3085},         /* ゆゅ */
    {0x3088, 0x3087},         /* よょ */
    {0x308F, 0x308E},         /* わゎ */
};

static int is_katakana(uint32_t cp)
{
    return cp >= 0x30A1 && cp <= 0x30F6;
}

uint32_t kana_to_katakana(uint32_t cp)
{
    if (cp >= 0x3041 && cp <= 0x3096) {
        return cp + 0x60;
    }
    return cp;
}

uint32_t kana_cycle(uint32_t cp)
{
    uint32_t offset = 0;
    if (is_katakana(cp)) {
        offset = 0x60;
        cp -= 0x60;
    }
    for (size_t i = 0; i < sizeof(cycles) / sizeof(cycles[0]); i++) {
        size_t n = 0;
        while (n < 4 && cycles[i][n] != 0) {
            n++;
        }
        for (size_t j = 0; j < n; j++) {
            if (cycles[i][j] == cp) {
                return (uint32_t)cycles[i][(j + 1) % n] + offset;
            }
        }
    }
    return 0;
}

uint32_t utf8_decode(const char *str, size_t *len)
{
    const unsigned char *s = (const unsigned char *)str;
    size_t n;
    uint32_t cp;

    if (s[0] < 0x80) {
        n = 1;
        cp = s[0];
    } else if ((s[0] & 0xE0) == 0xC0) {
        n = 2;
        cp = s[0] & 0x1F;
    } else if ((s[0] & 0xF0) == 0xE0) {
        n = 3;
        cp = s[0] & 0x0F;
    } else if ((s[0] & 0xF8) == 0xF0) {
        n = 4;
        cp = s[0] & 0x07;
    } else {
        *len = 1;
        return 0xFFFD;
    }
    for (size_t i = 1; i < n; i++) {
        if ((s[i] & 0xC0) != 0x80) {
            *len = 1;
            return 0xFFFD;
        }
        cp = (cp << 6) | (s[i] & 0x3F);
    }
    *len = n;
    return cp;
}

size_t utf8_encode(uint32_t cp, char out[5])
{
    size_t n;
    if (cp < 0x80) {
        out[0] = (char)cp;
        n = 1;
    } else if (cp < 0x800) {
        out[0] = (char)(0xC0 | (cp >> 6));
        out[1] = (char)(0x80 | (cp & 0x3F));
        n = 2;
    } else if (cp < 0x10000) {
        out[0] = (char)(0xE0 | (cp >> 12));
        out[1] = (char)(0x80 | ((cp >> 6) & 0x3F));
        out[2] = (char)(0x80 | (cp & 0x3F));
        n = 3;
    } else {
        out[0] = (char)(0xF0 | (cp >> 18));
        out[1] = (char)(0x80 | ((cp >> 12) & 0x3F));
        out[2] = (char)(0x80 | ((cp >> 6) & 0x3F));
        out[3] = (char)(0x80 | (cp & 0x3F));
        n = 4;
    }
    out[n] = '\0';
    return n;
}

size_t utf8_offset(const char *s, size_t char_index)
{
    size_t off = 0;
    while (char_index > 0 && s[off] != '\0') {
        size_t len;
        (void)utf8_decode(s + off, &len);
        off += len;
        char_index--;
    }
    return off;
}

/* ---------- Numeric / QWERTY ---------- */

const flick_key_t flick_num_keys[FLICK_NUM_KEY_COUNT] = {
    {{"1"}}, {{"2"}}, {{"3"}},
    {{"4"}}, {{"5"}}, {{"6"}},
    {{"7"}}, {{"8"}}, {{"9"}},
    {{"0", "-", "+", "*", "/"}},
    {{"(", "<", "[", ")", "]"}},
    {{".", ",", ":", "%", "#"}},
};

const flick_key_t flick_qwerty_keys[FLICK_QWERTY_KEY_COUNT] = {
    /* Top row: flick up for digits */
    {{"q", NULL, "1"}}, {{"w", NULL, "2"}}, {{"e", NULL, "3"}}, {{"r", NULL, "4"}}, {{"t", NULL, "5"}},
    {{"y", NULL, "6"}}, {{"u", NULL, "7"}}, {{"i", NULL, "8"}}, {{"o", NULL, "9"}}, {{"p", NULL, "0"}},
    {{"a"}}, {{"s"}}, {{"d"}}, {{"f"}}, {{"g"}}, {{"h"}}, {{"j"}}, {{"k"}}, {{"l"}},
    {{"z"}}, {{"x"}}, {{"c"}}, {{"v"}}, {{"b"}}, {{"n"}}, {{"m"}},
    {{".", ",", "?", "!", "'"}},
};

uint32_t ascii_to_upper(uint32_t cp)
{
    return (cp >= 'a' && cp <= 'z') ? cp - 0x20 : cp;
}
