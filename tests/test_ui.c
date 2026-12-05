/**
 * ヘッドレス UI テスト: メモリ上のディスプレイと疑似ポインタで
 * タップ/フリックを流し込み、テキストエリアの内容を検証する。
 *   ./build/test_ui [スクリーンショット出力ディレクトリ]
 */
#include "flick_ui.h"
#include "lvgl.h"

#include <stdio.h>
#include <string.h>

#define W 320
#define H 240

LV_FONT_DECLARE(font_kana_14);
LV_FONT_DECLARE(font_kana_20);
LV_FONT_DECLARE(font_kana_28);

static uint16_t fb[H][W];
static uint8_t draw_buf[W * 40 * 2];
static uint32_t now_ms;
static lv_point_t ptr;
static bool ptr_down;
static int failures;
static const char *shot_dir;

static uint32_t tick_cb(void)
{
    return now_ms;
}

static void flush_cb(lv_display_t *d, const lv_area_t *a, uint8_t *px)
{
    uint16_t *src = (uint16_t *)px;
    for (int32_t y = a->y1; y <= a->y2; y++) {
        for (int32_t x = a->x1; x <= a->x2; x++) {
            fb[y][x] = *src++;
        }
    }
    lv_display_flush_ready(d);
}

static void read_cb(lv_indev_t *i, lv_indev_data_t *data)
{
    (void)i;
    data->point = ptr;
    data->state = ptr_down ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

static void run(uint32_t ms)
{
    for (uint32_t t = 0; t < ms; t += 5) {
        now_ms += 5;
        lv_timer_handler();
    }
}

static lv_obj_t *find_label(lv_obj_t *obj, const char *text)
{
    if (lv_obj_check_type(obj, &lv_label_class) && strcmp(lv_label_get_text(obj), text) == 0) {
        return obj;
    }
    for (uint32_t i = 0; i < lv_obj_get_child_count(obj); i++) {
        lv_obj_t *r = find_label(lv_obj_get_child(obj, (int32_t)i), text);
        if (r) {
            return r;
        }
    }
    return NULL;
}

static lv_point_t key_center(const char *label)
{
    lv_obj_t *l = find_label(lv_screen_active(), label);
    lv_point_t p = {-1, -1};
    if (!l) {
        fprintf(stderr, "key not found: %s\n", label);
        failures++;
        return p;
    }
    lv_area_t a;
    lv_obj_get_coords(lv_obj_get_parent(l), &a);
    p.x = (a.x1 + a.x2) / 2;
    p.y = (a.y1 + a.y2) / 2;
    return p;
}

static void press(lv_point_t p)
{
    ptr = p;
    ptr_down = true;
    run(50);
}

static void move_by(int dx, int dy)
{
    /* 何段階かに分けて動かす（実際の指の動きに近づける） */
    lv_point_t s = ptr;
    for (int k = 1; k <= 4; k++) {
        ptr.x = s.x + dx * k / 4;
        ptr.y = s.y + dy * k / 4;
        run(20);
    }
}

static void release(void)
{
    ptr_down = false;
    run(50);
}

static void tap(const char *label)
{
    press(key_center(label));
    release();
}

static void flick(const char *label, int dx, int dy)
{
    press(key_center(label));
    move_by(dx, dy);
    release();
}

static void expect_text(const char *expected, int line)
{
    const char *got = lv_textarea_get_text(flick_ui_get_textarea());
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
    lv_refr_now(NULL);
    char path[512];
    snprintf(path, sizeof(path), "%s/%s.bmp", shot_dir, name);
    FILE *f = fopen(path, "wb");
    if (!f) {
        return;
    }
    uint32_t row = W * 3, size = 54 + row * H;
    uint8_t hdr[54] = {'B', 'M'};
    memcpy(hdr + 2, &size, 4);
    hdr[10] = 54;
    hdr[14] = 40;
    int32_t w = W, h = -H; /* top-down */
    memcpy(hdr + 18, &w, 4);
    memcpy(hdr + 22, &h, 4);
    hdr[26] = 1;
    hdr[28] = 24;
    fwrite(hdr, 1, 54, f);
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {
            uint16_t c = fb[y][x];
            uint8_t bgr[3] = {(uint8_t)((c & 0x1F) << 3), (uint8_t)(((c >> 5) & 0x3F) << 2),
                              (uint8_t)((c >> 11) << 3)};
            fwrite(bgr, 1, 3, f);
        }
    }
    fclose(f);
    printf("saved %s\n", path);
}

int main(int argc, char **argv)
{
    shot_dir = argc > 1 ? argv[1] : NULL;

    lv_init();
    lv_tick_set_cb(tick_cb);
    lv_display_t *disp = lv_display_create(W, H);
    lv_display_set_flush_cb(disp, flush_cb);
    lv_display_set_buffers(disp, draw_buf, NULL, sizeof(draw_buf), LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_indev_t *indev = lv_indev_create();
    lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(indev, read_cb);

    static lv_font_t f14, f20, f28;
    f14 = font_kana_14;
    f14.fallback = &lv_font_montserrat_14;
    f20 = font_kana_20;
    f20.fallback = &lv_font_montserrat_16;
    f28 = font_kana_28;
    f28.fallback = &lv_font_montserrat_24;
    flick_ui_config_t cfg = {.font = &f20, .font_big = &f28, .font_small = &f14, .layout = FLICK_LAYOUT_A, .threshold = 15};
    flick_ui_create(lv_screen_active(), &cfg);
    run(100);

    /* --- レイアウト A --- */
    tap("あ");
    EXPECT("あ");
    flick("か", 0, -30); /* 上 → く */
    EXPECT("あく");
    tap("゛゜小");
    EXPECT("あぐ");
    flick("は", -30, 0); /* 左 → ひ */
    tap("゛゜小");
    tap("゛゜小");
    EXPECT("あぐぴ");
    flick("か", 8, -8); /* しきい値未満 → か */
    EXPECT("あぐぴか");
    flick("わ", 0, 20); /* 下は未割当 → 何も入らない */
    EXPECT("あぐぴか");

    /* ガイド表示中のスクリーンショット */
    press(key_center("た"));
    move_by(0, -25);
    save_bmp("layout_a_flick");
    release();
    EXPECT("あぐぴかつ");

    /* --- A→B 切替（テキストは保持） --- */
    tap("→B");
    run(50);
    if (flick_ui_get_layout() != FLICK_LAYOUT_B) {
        fprintf(stderr, "layout did not switch to B\n");
        failures++;
    }
    EXPECT("あぐぴかつ");
    tap(LV_SYMBOL_BACKSPACE);
    EXPECT("あぐぴか");

    /* カタカナ */
    tap("カナ");
    run(50);
    flick("ハ", 30, 0); /* 右 → ヘ */
    tap("゛゜小");
    EXPECT("あぐぴかベ");
    flick("ア", 0, -30); /* ウ → ゥ */
    tap("゛゜小");
    EXPECT("あぐぴかベゥ");

    /* カーソル移動して途中に挿入 */
    tap(LV_SYMBOL_LEFT);
    tap(LV_SYMBOL_LEFT);
    tap("空白");
    EXPECT("あぐぴか　ベゥ");

    press(key_center("ヤ"));
    move_by(-25, 0);
    save_bmp("layout_b_flick");
    release();
    EXPECT("あぐぴか　「ベゥ");

    /* --- C: 数字テンキー（配置 B のまま） --- */
    tap("123");
    if (flick_ui_get_mode() != FLICK_MODE_NUM || flick_ui_get_effective_layout() != FLICK_LAYOUT_B) {
        fprintf(stderr, "expected NUM mode in layout B\n");
        failures++;
    }
    tap("CLR");
    EXPECT("");
    tap("1");
    tap("2");
    flick("0", 0, -30); /* 上 → + */
    tap("3");
    flick("()[]", 30, 0); /* 右 → ) */
    tap("space");
    EXPECT("12+3) ");
    press(key_center("0"));
    move_by(-25, 0);
    save_bmp("num_b_flick");
    release();
    EXPECT("12+3) -");

    /* --- D: QWERTY（配置は A に強制、選択中の B は保持） --- */
    tap("ABC");
    if (flick_ui_get_mode() != FLICK_MODE_QWERTY || flick_ui_get_effective_layout() != FLICK_LAYOUT_A ||
        flick_ui_get_layout() != FLICK_LAYOUT_B) {
        fprintf(stderr, "expected QWERTY mode shown in layout A\n");
        failures++;
    }
    tap(LV_SYMBOL_UP); /* シフト 1 回 → 次の 1 文字だけ大文字 */
    tap("H");
    tap("i");
    flick("q", 0, -25); /* 上 → 1 */
    tap(LV_SYMBOL_UP);
    tap(LV_SYMBOL_UP); /* 2 回 → 大文字固定 */
    tap("O");
    tap("K");
    tap(LV_SYMBOL_UP); /* 3 回目で解除 */
    flick(".,?!", 0, -25); /* 上 → ? */
    EXPECT("12+3) -Hi1OK?");
    run(300); /* 離した後のテーマの色戻りアニメーションを待つ */
    press(key_center("g"));
    save_bmp("qwerty_press");
    release();
    EXPECT("12+3) -Hi1OK?g");

    /* かなに戻ると配置 B に復帰 */
    tap("あいう");
    if (flick_ui_get_mode() != FLICK_MODE_KANA || flick_ui_get_effective_layout() != FLICK_LAYOUT_B) {
        fprintf(stderr, "expected KANA mode back in layout B\n");
        failures++;
    }
    tap(LV_SYMBOL_BACKSPACE);
    EXPECT("12+3) -Hi1OK?");

    if (failures) {
        fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    printf("ui tests passed\n");
    return 0;
}
