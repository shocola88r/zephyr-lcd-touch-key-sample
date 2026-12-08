/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @brief Headless UI test: feeds taps and flicks through a fake pointer on an
 * in-memory display and checks the text area.
 *   ./build/test_ui [screenshot output directory]
 */
#include "headless.h"

#include <stdio.h>
#include <string.h>

static int failures;
static const char *shot_dir;

/**
 * @brief Checks the text area contents and records a failure if they differ.
 *
 * @param expected Expected UTF-8 text.
 * @param line     Source line for the error message.
 */
static void expect_text(const char *expected, int line)
{
    const char *got = hl_text();
    if (strcmp(got, expected) != 0) {
        fprintf(stderr, "test_ui.c:%d: expected \"%s\" got \"%s\"\n", line, expected, got);
        failures++;
    }
}
#define EXPECT(s) expect_text((s), __LINE__)

/**
 * @brief Saves a screenshot when an output directory was given.
 *
 * @param name File name without extension.
 */
static void save_bmp(const char *name)
{
    if (!shot_dir) {
        return;
    }
    char path[512];
    snprintf(path, sizeof(path), "%s/%s.bmp", shot_dir, name);
    if (hl_save_bmp(path)) {
        printf("saved %s\n", path);
    }
}

int main(int argc, char **argv)
{
    shot_dir = argc > 1 ? argv[1] : NULL;
    hl_init(FLICK_LAYOUT_A, FLICK_MODE_KANA);

    /* --- Layout A --- */
    hl_tap("あ");
    EXPECT("あ");
    hl_flick("か", 0, -30); /* up -> く */
    EXPECT("あく");
    hl_tap("゛゜小");
    EXPECT("あぐ");
    hl_flick("は", -30, 0); /* left -> ひ */
    hl_tap("゛゜小");
    hl_tap("゛゜小");
    EXPECT("あぐぴ");
    hl_flick("か", 8, -8); /* below threshold -> か */
    EXPECT("あぐぴか");
    hl_flick("わ", 0, 20); /* down is unassigned -> nothing */
    EXPECT("あぐぴか");

    /* Screenshot while the guide is shown */
    hl_press(hl_key_center("た"));
    hl_move_by(0, -25);
    save_bmp("layout_a_flick");
    hl_release();
    EXPECT("あぐぴかつ");

    /* --- Switch A -> B (text is kept) --- */
    hl_tap("→B");
    hl_run(50);
    if (flick_ui_get_layout() != FLICK_LAYOUT_B) {
        fprintf(stderr, "layout did not switch to B\n");
        failures++;
    }
    EXPECT("あぐぴかつ");
    hl_tap(LV_SYMBOL_BACKSPACE);
    EXPECT("あぐぴか");

    /* Katakana */
    hl_tap("カナ");
    hl_run(50);
    hl_flick("ハ", 30, 0); /* right -> ヘ */
    hl_tap("゛゜小");
    EXPECT("あぐぴかベ");
    hl_flick("ア", 0, -30); /* ウ -> ゥ */
    hl_tap("゛゜小");
    EXPECT("あぐぴかベゥ");

    /* Move the cursor and insert in the middle */
    hl_tap(LV_SYMBOL_LEFT);
    hl_tap(LV_SYMBOL_LEFT);
    hl_tap("空白");
    EXPECT("あぐぴか　ベゥ");

    hl_press(hl_key_center("ヤ"));
    hl_move_by(-25, 0);
    save_bmp("layout_b_flick");
    hl_release();
    EXPECT("あぐぴか　「ベゥ");

    /* --- C: numeric keypad (still layout B) --- */
    hl_tap("123");
    if (flick_ui_get_mode() != FLICK_MODE_NUM || flick_ui_get_effective_layout() != FLICK_LAYOUT_B) {
        fprintf(stderr, "expected NUM mode in layout B\n");
        failures++;
    }
    hl_tap("CLR");
    EXPECT("");
    hl_tap("1");
    hl_tap("2");
    hl_flick("0", 0, -30); /* up -> + */
    hl_tap("3");
    hl_flick("()[]", 30, 0); /* right -> ) */
    hl_tap("space");
    EXPECT("12+3) ");
    hl_press(hl_key_center("0"));
    hl_move_by(-25, 0);
    save_bmp("num_b_flick");
    hl_release();
    EXPECT("12+3) -");

    /* --- D: QWERTY (shown in layout A; the chosen B is kept) --- */
    hl_tap("ABC");
    if (flick_ui_get_mode() != FLICK_MODE_QWERTY || flick_ui_get_effective_layout() != FLICK_LAYOUT_A ||
        flick_ui_get_layout() != FLICK_LAYOUT_B) {
        fprintf(stderr, "expected QWERTY mode shown in layout A\n");
        failures++;
    }
    hl_tap(LV_SYMBOL_UP); /* shift once -> next letter only */
    hl_tap("H");
    hl_tap("i");
    hl_flick("q", 0, -25); /* up -> 1 */
    hl_tap(LV_SYMBOL_UP);
    hl_tap(LV_SYMBOL_UP); /* twice -> caps lock */
    hl_tap("O");
    hl_tap("K");
    hl_tap(LV_SYMBOL_UP); /* third tap releases it */
    hl_flick(".,?!", 0, -25); /* up -> ? */
    EXPECT("12+3) -Hi1OK?");
    hl_run(300); /* wait for the theme's release color transition */
    hl_press(hl_key_center("g"));
    save_bmp("qwerty_press");
    hl_release();
    EXPECT("12+3) -Hi1OK?g");

    /* Back to kana restores layout B */
    hl_tap("あいう");
    if (flick_ui_get_mode() != FLICK_MODE_KANA || flick_ui_get_effective_layout() != FLICK_LAYOUT_B) {
        fprintf(stderr, "expected KANA mode back in layout B\n");
        failures++;
    }
    hl_tap(LV_SYMBOL_BACKSPACE);
    EXPECT("12+3) -Hi1OK?");

    failures += hl_errors();
    if (failures) {
        fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    printf("ui tests passed\n");
    return 0;
}
