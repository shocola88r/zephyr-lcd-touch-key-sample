/*
 * SPDX-License-Identifier: Apache-2.0
 */

#include "headless.h"

#include <stdio.h>
#include <string.h>

LV_FONT_DECLARE(font_kana_14);
LV_FONT_DECLARE(font_kana_20);
LV_FONT_DECLARE(font_kana_28);

static uint16_t fb[HL_H][HL_W];
static uint8_t draw_buf[HL_W * 40 * 2];
static uint32_t now_ms;
static lv_point_t ptr;
static bool ptr_down;
static int errors;
static void (*frame_hook)(uint32_t);

static int move_steps = 4;
static uint32_t move_step_ms = 20;
static uint32_t hold_ms = 50;

static uint32_t tick_cb(void)
{
    return now_ms;
}

/** LVGL flush callback: copies the rendered area into the framebuffer. */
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

/** LVGL input callback: reports the fake pointer. */
static void read_cb(lv_indev_t *i, lv_indev_data_t *data)
{
    (void)i;
    data->point = ptr;
    data->state = ptr_down ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

void hl_init(flick_layout_t layout, flick_mode_t mode)
{
    lv_init();
    lv_tick_set_cb(tick_cb);
    lv_display_t *disp = lv_display_create(HL_W, HL_H);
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
    flick_ui_config_t cfg = {
        .font = &f20,
        .font_big = &f28,
        .font_small = &f14,
        .layout = layout,
        .mode = mode,
        .threshold = 15,
    };
    flick_ui_create(lv_screen_active(), &cfg);
    hl_run(100);
}

void hl_set_motion(int steps, uint32_t step_ms, uint32_t hold)
{
    move_steps = steps > 0 ? steps : 1;
    move_step_ms = step_ms;
    hold_ms = hold;
}

void hl_set_frame_hook(void (*hook)(uint32_t))
{
    frame_hook = hook;
}

void hl_run(uint32_t ms)
{
    for (uint32_t t = 0; t < ms; t += 5) {
        now_ms += 5;
        lv_timer_handler();
        if (frame_hook) {
            frame_hook(now_ms);
        }
    }
}

/**
 * @brief Searches a widget tree for a label with the given text.
 *
 * @param obj  Root of the search.
 * @param text Exact label text.
 *
 * @return The first matching label, or NULL.
 */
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

lv_point_t hl_key_center(const char *label)
{
    lv_obj_t *l = find_label(lv_screen_active(), label);
    lv_point_t p = {-1, -1};
    if (!l) {
        fprintf(stderr, "key not found: %s\n", label);
        errors++;
        return p;
    }
    lv_area_t a;
    lv_obj_get_coords(lv_obj_get_parent(l), &a);
    p.x = (a.x1 + a.x2) / 2;
    p.y = (a.y1 + a.y2) / 2;
    return p;
}

void hl_press(lv_point_t p)
{
    ptr = p;
    ptr_down = true;
    hl_run(hold_ms);
}

void hl_move_by(int dx, int dy)
{
    /* Move in several steps, like a real finger */
    lv_point_t s = ptr;
    for (int k = 1; k <= move_steps; k++) {
        ptr.x = s.x + dx * k / move_steps;
        ptr.y = s.y + dy * k / move_steps;
        hl_run(move_step_ms);
    }
}

void hl_release(void)
{
    ptr_down = false;
    hl_run(hold_ms);
}

void hl_tap(const char *label)
{
    hl_press(hl_key_center(label));
    hl_release();
}

void hl_flick(const char *label, int dx, int dy)
{
    hl_press(hl_key_center(label));
    hl_move_by(dx, dy);
    hl_release();
}

const char *hl_text(void)
{
    return lv_textarea_get_text(flick_ui_get_textarea());
}

bool hl_pointer(lv_point_t *p)
{
    *p = ptr;
    return ptr_down;
}

void hl_pixel_rgb(int x, int y, uint8_t rgb[3])
{
    uint16_t c = fb[y][x];
    rgb[0] = (uint8_t)((c >> 11) << 3);
    rgb[1] = (uint8_t)(((c >> 5) & 0x3F) << 2);
    rgb[2] = (uint8_t)((c & 0x1F) << 3);
}

bool hl_save_bmp(const char *path)
{
    lv_refr_now(NULL);
    FILE *f = fopen(path, "wb");
    if (!f) {
        return false;
    }
    uint32_t size = 54 + HL_W * 3 * HL_H;
    uint8_t hdr[54] = {'B', 'M'};
    memcpy(hdr + 2, &size, 4);
    hdr[10] = 54;
    hdr[14] = 40;
    int32_t w = HL_W, h = -HL_H; /* top-down */
    memcpy(hdr + 18, &w, 4);
    memcpy(hdr + 22, &h, 4);
    hdr[26] = 1;
    hdr[28] = 24;
    fwrite(hdr, 1, 54, f);
    for (int y = 0; y < HL_H; y++) {
        for (int x = 0; x < HL_W; x++) {
            uint8_t rgb[3];
            hl_pixel_rgb(x, y, rgb);
            uint8_t bgr[3] = {rgb[2], rgb[1], rgb[0]};
            fwrite(bgr, 1, 3, f);
        }
    }
    fclose(f);
    return true;
}

int hl_errors(void)
{
    return errors;
}
