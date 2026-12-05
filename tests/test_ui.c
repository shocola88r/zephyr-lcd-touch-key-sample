/**
 * ヘッドレス UI テスト: メモリ上のディスプレイと疑似ポインタで
 * タップ/フリックを流し込み、テキストエリアの内容を検証する。
 *   ./build/test_ui [スクリーンショット出力ディレクトリ]
 */
#include "headless.h"

#include <stdio.h>
#include <string.h>

static int failures;
static const char *shot_dir;

static void expect_text(const char *expected, int line)
{
    const char *got = hl_text();
    if (strcmp(got, expected) != 0) {
        fprintf(stderr, "test_ui.c:%d: expected \"%s\" got \"%s\"\n", line, expected, got);
        failures++;
    }
}
#define EXPECT(s) expect_text((s), __LINE__)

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

    /* --- レイアウト A --- */
    hl_tap("あ");
    EXPECT("あ");
    hl_flick("か", 0, -30); /* 上 → く */
    EXPECT("あく");
    hl_tap("゛゜小");
    EXPECT("あぐ");
    hl_flick("は", -30, 0); /* 左 → ひ */
    hl_tap("゛゜小");
    hl_tap("゛゜小");
    EXPECT("あぐぴ");
    hl_flick("か", 8, -8); /* しきい値未満 → か */
    EXPECT("あぐぴか");
    hl_flick("わ", 0, 20); /* 下は未割当 → 何も入らない */
    EXPECT("あぐぴか");

    /* ガイド表示中のスクリーンショット */
    hl_press(hl_key_center("た"));
    hl_move_by(0, -25);
    save_bmp("layout_a_flick");
    hl_release();
    EXPECT("あぐぴかつ");

    /* --- A→B 切替（テキストは保持） --- */
    hl_tap("→B");
    hl_run(50);
    if (flick_ui_get_layout() != FLICK_LAYOUT_B) {
        fprintf(stderr, "layout did not switch to B\n");
        failures++;
    }
    EXPECT("あぐぴかつ");
    hl_tap(LV_SYMBOL_BACKSPACE);
    EXPECT("あぐぴか");

    /* カタカナ */
    hl_tap("カナ");
    hl_run(50);
    hl_flick("ハ", 30, 0); /* 右 → ヘ */
    hl_tap("゛゜小");
    EXPECT("あぐぴかベ");
    hl_flick("ア", 0, -30); /* ウ → ゥ */
    hl_tap("゛゜小");
    EXPECT("あぐぴかベゥ");

    /* カーソル移動して途中に挿入 */
    hl_tap(LV_SYMBOL_LEFT);
    hl_tap(LV_SYMBOL_LEFT);
    hl_tap("空白");
    EXPECT("あぐぴか　ベゥ");

    hl_press(hl_key_center("ヤ"));
    hl_move_by(-25, 0);
    save_bmp("layout_b_flick");
    hl_release();
    EXPECT("あぐぴか　「ベゥ");

    /* --- C: 数字テンキー（配置 B のまま） --- */
    hl_tap("123");
    if (flick_ui_get_mode() != FLICK_MODE_NUM || flick_ui_get_effective_layout() != FLICK_LAYOUT_B) {
        fprintf(stderr, "expected NUM mode in layout B\n");
        failures++;
    }
    hl_tap("CLR");
    EXPECT("");
    hl_tap("1");
    hl_tap("2");
    hl_flick("0", 0, -30); /* 上 → + */
    hl_tap("3");
    hl_flick("()[]", 30, 0); /* 右 → ) */
    hl_tap("space");
    EXPECT("12+3) ");
    hl_press(hl_key_center("0"));
    hl_move_by(-25, 0);
    save_bmp("num_b_flick");
    hl_release();
    EXPECT("12+3) -");

    /* --- D: QWERTY（配置は A に強制、選択中の B は保持） --- */
    hl_tap("ABC");
    if (flick_ui_get_mode() != FLICK_MODE_QWERTY || flick_ui_get_effective_layout() != FLICK_LAYOUT_A ||
        flick_ui_get_layout() != FLICK_LAYOUT_B) {
        fprintf(stderr, "expected QWERTY mode shown in layout A\n");
        failures++;
    }
    hl_tap(LV_SYMBOL_UP); /* シフト 1 回 → 次の 1 文字だけ大文字 */
    hl_tap("H");
    hl_tap("i");
    hl_flick("q", 0, -25); /* 上 → 1 */
    hl_tap(LV_SYMBOL_UP);
    hl_tap(LV_SYMBOL_UP); /* 2 回 → 大文字固定 */
    hl_tap("O");
    hl_tap("K");
    hl_tap(LV_SYMBOL_UP); /* 3 回目で解除 */
    hl_flick(".,?!", 0, -25); /* 上 → ? */
    EXPECT("12+3) -Hi1OK?");
    hl_run(300); /* 離した後のテーマの色戻りアニメーションを待つ */
    hl_press(hl_key_center("g"));
    save_bmp("qwerty_press");
    hl_release();
    EXPECT("12+3) -Hi1OK?g");

    /* かなに戻ると配置 B に復帰 */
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
