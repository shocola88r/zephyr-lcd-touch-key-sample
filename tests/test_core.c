/*
 * SPDX-License-Identifier: Apache-2.0
 */

#include "flick_core.h"

#include <stdio.h>
#include <string.h>

static int failures = 0;

#define CHECK(cond)                                                    \
    do {                                                               \
        if (!(cond)) {                                                 \
            fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__,     \
                    __LINE__, #cond);                                  \
            failures++;                                                \
        }                                                              \
    } while (0)

static uint32_t cp_of(const char *s)
{
    size_t len;
    return utf8_decode(s, &len);
}

static void test_detect(void)
{
    CHECK(flick_detect(0, 0, 15) == FLICK_C);
    CHECK(flick_detect(10, 10, 15) == FLICK_C);
    CHECK(flick_detect(-20, 3, 15) == FLICK_L);
    CHECK(flick_detect(20, -3, 15) == FLICK_R);
    CHECK(flick_detect(2, -20, 15) == FLICK_U);
    CHECK(flick_detect(-2, 20, 15) == FLICK_D);
}

static void test_cycle(void)
{
    CHECK(kana_cycle(cp_of("か")) == cp_of("が"));
    CHECK(kana_cycle(cp_of("が")) == cp_of("か"));
    CHECK(kana_cycle(cp_of("は")) == cp_of("ば"));
    CHECK(kana_cycle(cp_of("ば")) == cp_of("ぱ"));
    CHECK(kana_cycle(cp_of("ぱ")) == cp_of("は"));
    CHECK(kana_cycle(cp_of("つ")) == cp_of("っ"));
    CHECK(kana_cycle(cp_of("っ")) == cp_of("づ"));
    CHECK(kana_cycle(cp_of("づ")) == cp_of("つ"));
    CHECK(kana_cycle(cp_of("ハ")) == cp_of("バ"));
    CHECK(kana_cycle(cp_of("ウ")) == cp_of("ゥ"));
    CHECK(kana_cycle(cp_of("ゥ")) == cp_of("ヴ"));
    CHECK(kana_cycle(cp_of("ん")) == 0);
    CHECK(kana_cycle('a') == 0);
}

static void test_katakana(void)
{
    CHECK(kana_to_katakana(cp_of("あ")) == cp_of("ア"));
    CHECK(kana_to_katakana(cp_of("ゔ")) == cp_of("ヴ"));
    CHECK(kana_to_katakana(cp_of("ー")) == cp_of("ー"));
    CHECK(kana_to_katakana(cp_of("、")) == cp_of("、"));
}

static void test_utf8(void)
{
    char buf[5];
    CHECK(utf8_encode(cp_of("ぱ"), buf) == 3 && strcmp(buf, "ぱ") == 0);
    CHECK(utf8_encode('A', buf) == 1 && strcmp(buf, "A") == 0);
    const char *s = "aあいb";
    CHECK(utf8_offset(s, 0) == 0);
    CHECK(utf8_offset(s, 1) == 1);
    CHECK(utf8_offset(s, 2) == 4);
    CHECK(utf8_offset(s, 3) == 7);
    CHECK(utf8_offset(s, 99) == strlen(s));
}

static void test_table(void)
{
    for (int i = 0; i < FLICK_KANA_KEY_COUNT; i++) {
        CHECK(flick_kana_keys[i].out[FLICK_C] != NULL);
    }
    CHECK(strcmp(flick_kana_keys[0].out[FLICK_U], "う") == 0);
    CHECK(flick_kana_keys[9].out[FLICK_D] == NULL);
    for (int i = 0; i < FLICK_NUM_KEY_COUNT; i++) {
        CHECK(flick_num_keys[i].out[FLICK_C] != NULL);
    }
    CHECK(strcmp(flick_num_keys[FLICK_NUM_0].out[FLICK_U], "+") == 0);
    for (int i = 0; i < FLICK_QWERTY_KEY_COUNT; i++) {
        CHECK(flick_qwerty_keys[i].out[FLICK_C] != NULL);
    }
    CHECK(strcmp(flick_qwerty_keys[0].out[FLICK_U], "1") == 0);
    CHECK(strcmp(flick_qwerty_keys[9].out[FLICK_U], "0") == 0);
    CHECK(strcmp(flick_qwerty_keys[25].out[FLICK_C], "m") == 0);
}

static void test_upper(void)
{
    CHECK(ascii_to_upper('a') == 'A');
    CHECK(ascii_to_upper('z') == 'Z');
    CHECK(ascii_to_upper('A') == 'A');
    CHECK(ascii_to_upper('1') == '1');
    CHECK(ascii_to_upper(cp_of("あ")) == cp_of("あ"));
}

int main(void)
{
    test_detect();
    test_cycle();
    test_katakana();
    test_utf8();
    test_table();
    test_upper();
    if (failures) {
        fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    printf("all tests passed\n");
    return 0;
}
