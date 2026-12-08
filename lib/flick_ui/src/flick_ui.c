/*
 * SPDX-License-Identifier: Apache-2.0
 */

#include "flick_ui.h"

#include "flick_core.h"

#include <stdbool.h>

#define KEY_GAP 2

/* ---------- Key map definitions ---------- */

typedef enum {
    K_NONE,     /* gap (e.g. the margins of the QWERTY middle row) */
    K_CHAR,     /* flick key (tap = center) */
    K_MOD,      /* ゛゜小 */
    K_BS,
    K_LEFT,
    K_RIGHT,
    K_SPACE,
    K_ENTER,
    K_LAYOUT,   /* switch layout A/B */
    K_KANAMODE, /* hiragana / katakana */
    K_MODE,     /* switch mode: kana -> numeric -> QWERTY */
    K_SHIFT,
    K_CLEAR,
} key_type_t;

typedef struct {
    key_type_t type;
    const flick_key_t *fk; /* for K_CHAR */
    const char *label;     /* NULL: show fk's center output (after conversion) */
    uint8_t w;             /* relative width within the row */
} key_def_t;

typedef struct {
    const key_def_t *keys;
    uint8_t count;
} row_def_t;

typedef struct {
    const row_def_t *rows;
    uint8_t count;
} keymap_t;

#define ROW(arr) {arr, sizeof(arr) / sizeof(arr[0])}
#define KMAP(arr) {arr, sizeof(arr) / sizeof(arr[0])}

#define CH(table, i) {K_CHAR, &(table)[i], NULL, 1}
#define CHL(table, i, lbl) {K_CHAR, &(table)[i], lbl, 1}
#define FN(type, lbl) {type, NULL, lbl, 1}

/* --- Kana (5 columns x 4 rows) --- */
static const key_def_t kana_r0[] = {FN(K_LAYOUT, NULL), CH(flick_kana_keys, 0), CH(flick_kana_keys, 1),
                                    CH(flick_kana_keys, 2), FN(K_BS, LV_SYMBOL_BACKSPACE)};
static const key_def_t kana_r1[] = {FN(K_LEFT, LV_SYMBOL_LEFT), CH(flick_kana_keys, 3), CH(flick_kana_keys, 4),
                                    CH(flick_kana_keys, 5), FN(K_RIGHT, LV_SYMBOL_RIGHT)};
static const key_def_t kana_r2[] = {FN(K_KANAMODE, NULL), CH(flick_kana_keys, 6), CH(flick_kana_keys, 7),
                                    CH(flick_kana_keys, 8), FN(K_SPACE, "空白")};
static const key_def_t kana_r3[] = {FN(K_MODE, "123"), FN(K_MOD, "゛゜小"), CH(flick_kana_keys, 9),
                                    CHL(flick_kana_keys, 10, "、。?!"), FN(K_ENTER, LV_SYMBOL_NEW_LINE)};
static const row_def_t kana_rows[] = {ROW(kana_r0), ROW(kana_r1), ROW(kana_r2), ROW(kana_r3)};

/* --- C: numeric keypad (5 columns x 4 rows) --- */
static const key_def_t num_r0[] = {FN(K_LAYOUT, NULL), CH(flick_num_keys, 0), CH(flick_num_keys, 1),
                                   CH(flick_num_keys, 2), FN(K_BS, LV_SYMBOL_BACKSPACE)};
static const key_def_t num_r1[] = {FN(K_LEFT, LV_SYMBOL_LEFT), CH(flick_num_keys, 3), CH(flick_num_keys, 4),
                                   CH(flick_num_keys, 5), FN(K_RIGHT, LV_SYMBOL_RIGHT)};
static const key_def_t num_r2[] = {FN(K_CLEAR, "CLR"), CH(flick_num_keys, 6), CH(flick_num_keys, 7),
                                   CH(flick_num_keys, 8), FN(K_SPACE, "space")};
static const key_def_t num_r3[] = {FN(K_MODE, "ABC"), CHL(flick_num_keys, FLICK_NUM_PAREN, "()[]"),
                                   CH(flick_num_keys, FLICK_NUM_0), CHL(flick_num_keys, FLICK_NUM_PUNCT, ".,:"),
                                   FN(K_ENTER, LV_SYMBOL_NEW_LINE)};
static const row_def_t num_rows[] = {ROW(num_r0), ROW(num_r1), ROW(num_r2), ROW(num_r3)};

/* --- D: QWERTY (widths add up to 20 per row) --- */
#define Q(i) {K_CHAR, &flick_qwerty_keys[i], NULL, 2}
static const key_def_t qw_r0[] = {Q(0), Q(1), Q(2), Q(3), Q(4), Q(5), Q(6), Q(7), Q(8), Q(9)};
static const key_def_t qw_r1[] = {{K_NONE, NULL, NULL, 1}, Q(10), Q(11), Q(12), Q(13), Q(14),
                                  Q(15), Q(16), Q(17), Q(18), {K_NONE, NULL, NULL, 1}};
static const key_def_t qw_r2[] = {{K_SHIFT, NULL, LV_SYMBOL_UP, 3}, Q(19), Q(20), Q(21), Q(22), Q(23), Q(24), Q(25),
                                  {K_BS, NULL, LV_SYMBOL_BACKSPACE, 3}};
static const key_def_t qw_r3[] = {{K_MODE, NULL, "あいう", 3}, {K_LEFT, NULL, LV_SYMBOL_LEFT, 2},
                                  {K_SPACE, NULL, "space", 7}, {K_RIGHT, NULL, LV_SYMBOL_RIGHT, 2},
                                  {K_CHAR, &flick_qwerty_keys[FLICK_QWERTY_PUNCT], ".,?!", 2},
                                  {K_ENTER, NULL, LV_SYMBOL_NEW_LINE, 4}};
static const row_def_t qw_rows[] = {ROW(qw_r0), ROW(qw_r1), ROW(qw_r2), ROW(qw_r3)};

static const keymap_t keymaps[FLICK_MODE_COUNT] = {
    [FLICK_MODE_KANA] = KMAP(kana_rows),
    [FLICK_MODE_NUM] = KMAP(num_rows),
    [FLICK_MODE_QWERTY] = KMAP(qw_rows),
};

/* Cell positions in the 3x3 guide grid (order C, L, U, R, D) */
static const uint8_t guide_col[FLICK_DIR_COUNT] = {1, 0, 1, 2, 1};
static const uint8_t guide_row[FLICK_DIR_COUNT] = {1, 1, 0, 1, 2};

typedef enum { SHIFT_OFF, SHIFT_ONCE, SHIFT_LOCK } shift_t;

static struct {
    lv_obj_t *root;
    lv_obj_t *ta;
    lv_obj_t *kb;
    lv_obj_t *guide;
    lv_obj_t *guide_cell[FLICK_DIR_COUNT];
    const lv_font_t *font;
    const lv_font_t *font_big;
    const lv_font_t *font_small;
    flick_layout_t layout;
    flick_mode_t mode;
    int threshold;
    bool katakana;
    shift_t shift;
    lv_point_t start;
    flick_dir_t dir;
} s;

/* ---------- Text handling ---------- */

/**
 * @brief Converts one character for the current mode.
 *
 * Applies hiragana -> katakana in kana mode and lowercase -> uppercase in
 * QWERTY mode while shift is active.
 *
 * @param in       UTF-8 string whose first character is converted.
 * @param[out] out Receives the converted character, NUL-terminated.
 */
static void to_output(const char *in, char out[5])
{
    size_t len;
    uint32_t cp = utf8_decode(in, &len);
    if (s.mode == FLICK_MODE_KANA && s.katakana) {
        cp = kana_to_katakana(cp);
    } else if (s.mode == FLICK_MODE_QWERTY && s.shift != SHIFT_OFF) {
        cp = ascii_to_upper(cp);
    }
    utf8_encode(cp, out);
}

/**
 * @brief Inserts one character at the cursor, converted for the current mode.
 *
 * @param str UTF-8 string whose first character is inserted.
 */
static void insert_char(const char *str)
{
    char buf[5];
    to_output(str, buf);
    lv_textarea_add_text(s.ta, buf);
}

/**
 * @brief Applies the ゛゜小 key to the character before the cursor.
 *
 * Does nothing at the start of the text or when the character has no other
 * form.
 */
static void apply_modifier(void)
{
    uint32_t pos = lv_textarea_get_cursor_pos(s.ta);
    if (pos == 0) {
        return;
    }
    const char *txt = lv_textarea_get_text(s.ta);
    size_t len;
    uint32_t cp = utf8_decode(txt + utf8_offset(txt, pos - 1), &len);
    uint32_t next = kana_cycle(cp);
    if (next == 0) {
        return;
    }
    char buf[5];
    utf8_encode(next, buf);
    lv_textarea_delete_char(s.ta);
    lv_textarea_add_text(s.ta, buf);
}

/* ---------- Flick guide ---------- */

static void guide_create(void)
{
    s.guide = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(s.guide);
    lv_obj_set_hidden(s.guide, true);
    lv_obj_set_clickable(s.guide, false);
    lv_obj_set_scrollable(s.guide, false);

    for (int d = 0; d < FLICK_DIR_COUNT; d++) {
        lv_obj_t *c = lv_label_create(s.guide);
        lv_obj_set_style_text_font(c, s.font_big, 0);
        lv_obj_set_style_text_align(c, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_style_bg_opa(c, LV_OPA_COVER, 0);
        lv_obj_set_style_radius(c, 6, 0);
        lv_obj_set_style_border_width(c, 1, 0);
        lv_obj_set_style_border_color(c, lv_color_hex(0x555555), 0);
        s.guide_cell[d] = c;
    }
}

/**
 * @brief Highlights one cell of the flick guide.
 *
 * @param dir Direction to highlight, or FLICK_DIR_COUNT for none.
 */
static void guide_highlight(flick_dir_t dir)
{
    for (int d = 0; d < FLICK_DIR_COUNT; d++) {
        bool on = (d == (int)dir);
        lv_obj_set_style_bg_color(s.guide_cell[d], on ? lv_color_hex(0x2F80ED) : lv_color_hex(0xF2F2F2), 0);
        lv_obj_set_style_text_color(s.guide_cell[d], on ? lv_color_white() : lv_color_black(), 0);
    }
}

/**
 * @brief Shows the 3x3 flick guide for a pressed key.
 *
 * The guide is centered on the key (above it in QWERTY mode) and kept on
 * screen. Unassigned directions are hidden.
 *
 * @param key The pressed key button.
 * @param fk  Outputs of the key.
 */
static void guide_show(lv_obj_t *key, const flick_key_t *fk)
{
    int32_t cell = lv_font_get_line_height(s.font_big) + 10;
    int32_t size = cell * 3;

    lv_area_t a;
    lv_obj_get_coords(key, &a);
    int32_t x = (a.x1 + a.x2) / 2 - size / 2;
    int32_t y;
    if (s.mode == FLICK_MODE_QWERTY) {
        /* Keys are small and hidden by the finger, so show the center cell above the key */
        y = a.y1 - cell * 2;
    } else {
        y = (a.y1 + a.y2) / 2 - size / 2;
    }

    /* Keep the guide on screen */
    x = LV_CLAMP(0, x, lv_obj_get_width(s.root) - size);
    y = LV_CLAMP(0, y, lv_obj_get_height(s.root) - size);

    lv_obj_set_pos(s.guide, x, y);
    lv_obj_set_size(s.guide, size, size);

    for (int d = 0; d < FLICK_DIR_COUNT; d++) {
        lv_obj_t *c = s.guide_cell[d];
        if (fk->out[d] == NULL) {
            lv_obj_set_hidden(c, true);
            continue;
        }
        char buf[5];
        to_output(fk->out[d], buf);
        lv_label_set_text(c, buf);
        lv_obj_set_pos(c, guide_col[d] * cell + 1, guide_row[d] * cell + 1);
        lv_obj_set_size(c, cell - 2, cell - 2);
        lv_obj_set_style_pad_top(c, (cell - 2 - lv_font_get_line_height(s.font_big)) / 2, 0);
        lv_obj_set_hidden(c, false);
    }
    guide_highlight(FLICK_C);
    lv_obj_set_hidden(s.guide, false);
}

static void guide_hide(void)
{
    lv_obj_set_hidden(s.guide, true);
}

/* ---------- Keyboard ---------- */

static void apply_layout(void);

static void rebuild_async(void *unused)
{
    (void)unused;
    apply_layout();
}

/** Rebuild outside the event handler, since it deletes the button being handled */
static void request_rebuild(void)
{
    lv_async_call(rebuild_async, NULL);
}

/**
 * @brief Returns whether a key repeats while held (backspace and cursor keys).
 *
 * @param t Key type.
 *
 * @return True for keys that act on press and repeat on long press.
 */
static bool is_repeat_key(key_type_t t)
{
    return t == K_BS || t == K_LEFT || t == K_RIGHT;
}

/**
 * @brief Runs the action of a function key.
 *
 * Keys that change the keyboard (layout, mode, kana, shift) rebuild it
 * asynchronously, because the handler runs on the button being deleted.
 *
 * @param k Definition of the pressed key.
 */
static void do_action(const key_def_t *k)
{
    switch (k->type) {
    case K_MOD:
        apply_modifier();
        break;
    case K_BS:
        lv_textarea_delete_char(s.ta);
        break;
    case K_LEFT:
        lv_textarea_cursor_left(s.ta);
        break;
    case K_RIGHT:
        lv_textarea_cursor_right(s.ta);
        break;
    case K_SPACE:
        lv_textarea_add_text(s.ta, s.mode == FLICK_MODE_KANA ? "　" : " ");
        break;
    case K_ENTER:
        lv_textarea_add_char(s.ta, '\n');
        break;
    case K_CLEAR:
        lv_textarea_set_text(s.ta, "");
        break;
    case K_LAYOUT:
        s.layout = (s.layout == FLICK_LAYOUT_A) ? FLICK_LAYOUT_B : FLICK_LAYOUT_A;
        request_rebuild();
        break;
    case K_KANAMODE:
        s.katakana = !s.katakana;
        request_rebuild();
        break;
    case K_MODE:
        s.mode = (flick_mode_t)((s.mode + 1) % FLICK_MODE_COUNT);
        s.shift = SHIFT_OFF;
        request_rebuild();
        break;
    case K_SHIFT:
        s.shift = (shift_t)((s.shift + 1) % 3);
        request_rebuild();
        break;
    case K_NONE:
    case K_CHAR:
        break;
    }
}

/**
 * @brief Handles LVGL events for every key.
 *
 * Character keys track the pointer from PRESSED to RELEASED and insert the
 * output for the detected direction. Repeat keys act on PRESSED and
 * LONG_PRESSED_REPEAT; other function keys act on CLICKED.
 *
 * @param e LVGL event; its user data is the key_def_t of the key.
 */
static void key_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    const key_def_t *k = lv_event_get_user_data(e);
    lv_obj_t *btn = lv_event_get_current_target(e);
    lv_indev_t *indev = lv_indev_active();
    lv_point_t p = {0, 0};
    if (indev) {
        lv_indev_get_point(indev, &p);
    }

    if (k->type == K_CHAR) {
        const flick_key_t *fk = k->fk;
        switch (code) {
        case LV_EVENT_PRESSED:
            s.start = p;
            s.dir = FLICK_C;
            guide_show(btn, fk);
            break;
        case LV_EVENT_PRESSING: {
            flick_dir_t d = flick_detect(p.x - s.start.x, p.y - s.start.y, s.threshold);
            if (d != s.dir) {
                s.dir = d;
                guide_highlight(fk->out[d] ? d : FLICK_DIR_COUNT);
            }
            break;
        }
        case LV_EVENT_RELEASED:
            LV_LOG_USER("flick dx=%4d dy=%4d -> %c %s", (int)(p.x - s.start.x), (int)(p.y - s.start.y),
                        "CLURD"[s.dir], fk->out[s.dir] ? fk->out[s.dir] : "(none)");
            guide_hide();
            if (fk->out[s.dir]) {
                insert_char(fk->out[s.dir]);
                if (s.shift == SHIFT_ONCE) {
                    s.shift = SHIFT_OFF;
                    request_rebuild();
                }
            }
            break;
        case LV_EVENT_PRESS_LOST:
            guide_hide();
            break;
        default:
            break;
        }
        return;
    }

    if (is_repeat_key(k->type)) {
        if (code == LV_EVENT_PRESSED || code == LV_EVENT_LONG_PRESSED_REPEAT) {
            do_action(k);
        }
    } else if (code == LV_EVENT_CLICKED) {
        do_action(k);
    }
}

/**
 * @brief Returns the label shown on a key.
 *
 * @param k   Key definition.
 * @param buf Scratch buffer for a converted character label.
 *
 * @return The label text: the explicit label, the converted center output of a
 *         character key, or a state-dependent label for toggle keys.
 */
static const char *key_label(const key_def_t *k, char buf[5])
{
    if (k->label) {
        return k->label;
    }
    switch (k->type) {
    case K_CHAR:
        to_output(k->fk->out[FLICK_C], buf);
        return buf;
    case K_KANAMODE:
        return s.katakana ? "かな" : "カナ";
    case K_LAYOUT:
        return s.layout == FLICK_LAYOUT_A ? "→B" : "→A";
    default:
        return "";
    }
}

/**
 * @brief Returns the background color of a key.
 *
 * @param k Key definition.
 *
 * @return White for character keys, blue shades for an active shift key, and grey
 *         for other function keys.
 */
static lv_color_t key_color(const key_def_t *k)
{
    if (k->type == K_CHAR) {
        return lv_color_hex(0xFFFFFF);
    }
    if (k->type == K_SHIFT && s.shift == SHIFT_ONCE) {
        return lv_color_hex(0xDCE8FF);
    }
    if (k->type == K_SHIFT && s.shift == SHIFT_LOCK) {
        return lv_color_hex(0x2F80ED);
    }
    return lv_color_hex(0xB8C0CC);
}

/**
 * @brief Creates the key buttons for the current mode inside the keyboard area.
 *
 * Each row is split by the relative key widths. Labels that do not fit use
 * the small font.
 */
static void build_keyboard(void)
{
    lv_obj_clean(s.kb);
    const keymap_t *km = &keymaps[s.mode];
    int32_t w = lv_obj_get_content_width(s.kb);
    int32_t h = lv_obj_get_content_height(s.kb);

    for (int r = 0; r < km->count; r++) {
        const row_def_t *row = &km->rows[r];
        int total = 0;
        for (int c = 0; c < row->count; c++) {
            total += row->keys[c].w;
        }
        int32_t y0 = h * r / km->count, y1 = h * (r + 1) / km->count;
        int acc = 0;

        for (int c = 0; c < row->count; c++) {
            const key_def_t *k = &row->keys[c];
            int32_t x0 = w * acc / total;
            acc += k->w;
            int32_t x1 = w * acc / total;
            if (k->type == K_NONE) {
                continue;
            }

            lv_obj_t *btn = lv_button_create(s.kb);
            lv_obj_set_pos(btn, x0 + KEY_GAP / 2, y0 + KEY_GAP / 2);
            lv_obj_set_size(btn, x1 - x0 - KEY_GAP, y1 - y0 - KEY_GAP);
            lv_obj_set_style_radius(btn, 4, 0);
            lv_obj_set_style_shadow_width(btn, 0, 0);
            lv_obj_set_style_pad_all(btn, 0, 0);
            lv_obj_set_style_bg_color(btn, key_color(k), 0);
            lv_obj_set_style_bg_color(btn, lv_color_hex(0x9EC5FE), LV_STATE_PRESSED);
            /* Keep the key pressed when a flick leaves it (otherwise LVGL sends PRESS_LOST) */
            lv_obj_set_press_lock(btn, true);
            /* Do not steal focus (and the cursor) from the text area */
            lv_obj_set_click_focusable(btn, false);
            lv_obj_add_event_cb(btn, key_event_cb, LV_EVENT_ALL, (void *)k);

            lv_obj_t *lbl = lv_label_create(btn);
            lv_obj_set_style_text_font(lbl, s.font, 0);
            bool dark = (k->type == K_SHIFT && s.shift == SHIFT_LOCK);
            lv_obj_set_style_text_color(lbl, dark ? lv_color_white() : lv_color_black(), 0);
            char buf[5];
            lv_label_set_text(lbl, key_label(k, buf));

            /* Use the small font for labels that do not fit the key */
            if (s.font_small) {
                /* Labels size to their content, so measure after layout */
                lv_obj_update_layout(lbl);
                if (lv_obj_get_width(lbl) > x1 - x0 - KEY_GAP - 4) {
                    lv_obj_set_style_text_font(lbl, s.font_small, 0);
                }
            }
            lv_obj_center(lbl);
        }
    }
}

flick_layout_t flick_ui_get_effective_layout(void)
{
    /* QWERTY needs the full width, so the keyboard is always at the bottom */
    return s.mode == FLICK_MODE_QWERTY ? FLICK_LAYOUT_A : s.layout;
}

/**
 * @brief Positions the text area and keyboard for the effective layout, then
 * rebuilds the keyboard.
 */
static void apply_layout(void)
{
    int32_t W = lv_obj_get_width(s.root);
    int32_t H = lv_obj_get_height(s.root);

    if (flick_ui_get_effective_layout() == FLICK_LAYOUT_A) {
        int32_t kb_h = H * 2 / 3;
        lv_obj_set_pos(s.ta, 0, 0);
        lv_obj_set_size(s.ta, W, H - kb_h);
        lv_obj_set_pos(s.kb, 0, H - kb_h);
        lv_obj_set_size(s.kb, W, kb_h);
    } else {
        int32_t kb_w = W * 2 / 3;
        lv_obj_set_pos(s.ta, 0, 0);
        lv_obj_set_size(s.ta, W - kb_w, H);
        lv_obj_set_pos(s.kb, W - kb_w, 0);
        lv_obj_set_size(s.kb, kb_w, H);
    }
    lv_obj_update_layout(s.root);
    build_keyboard();
}

/* ---------- Public API ---------- */

void flick_ui_create(lv_obj_t *parent, const flick_ui_config_t *cfg)
{
    s.root = parent;
    s.font = cfg->font;
    s.font_big = cfg->font_big;
    s.font_small = cfg->font_small;
    s.layout = cfg->layout;
    s.mode = cfg->mode;
    s.threshold = cfg->threshold > 0 ? cfg->threshold : 15;
    s.katakana = false;
    s.shift = SHIFT_OFF;

    lv_obj_set_scrollable(parent, false);
    lv_obj_set_style_bg_color(parent, lv_color_hex(0x2B2F36), 0);

    s.ta = lv_textarea_create(parent);
    lv_obj_set_style_text_font(s.ta, s.font, 0);
    lv_obj_set_style_radius(s.ta, 0, 0);
    lv_obj_add_state(s.ta, LV_STATE_FOCUSED); /* always show the cursor */

    s.kb = lv_obj_create(parent);
    lv_obj_set_scrollable(s.kb, false);
    lv_obj_set_style_pad_all(s.kb, 2, 0);
    lv_obj_set_style_radius(s.kb, 0, 0);
    lv_obj_set_style_border_width(s.kb, 0, 0);
    lv_obj_set_style_bg_color(s.kb, lv_color_hex(0x2B2F36), 0);

    guide_create();
    apply_layout();
}

void flick_ui_set_layout(flick_layout_t layout)
{
    s.layout = layout;
    apply_layout();
}

flick_layout_t flick_ui_get_layout(void)
{
    return s.layout;
}

void flick_ui_set_mode(flick_mode_t mode)
{
    s.mode = mode;
    s.shift = SHIFT_OFF;
    apply_layout();
}

flick_mode_t flick_ui_get_mode(void)
{
    return s.mode;
}

void flick_ui_set_threshold(int px)
{
    s.threshold = px;
}

lv_obj_t *flick_ui_get_textarea(void)
{
    return s.ta;
}
