/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @brief Port layer for the SDL simulator
 *   ./build/flick_sim [--layout A|B] [--mode kana|num|qwerty] [--threshold N] [--zoom N]
 */
#include "flick_ui.h"
#include "lvgl.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define SCREEN_W 320
#define SCREEN_H 240

LV_FONT_DECLARE(font_kana_14);
LV_FONT_DECLARE(font_kana_20);
LV_FONT_DECLARE(font_kana_28);

static lv_display_t *g_disp;
static int g_threshold;

/** Shows the current threshold in the window title and on stdout. */
static void update_title(void)
{
    char title[96];
    snprintf(title, sizeof(title), "flick sim  threshold=%dpx  (+/- or Up/Down)", g_threshold);
    lv_sdl_window_set_title(g_disp, title);
    printf("threshold = %d px\n", g_threshold);
}

/**
 * @brief Changes the flick threshold from the PC keyboard.
 *
 * '+' / '=' / ';' / Up increase it and '-' / Down decrease it, within 3-60 px.
 *
 * @param e LVGL key event.
 */
static void key_cb(lv_event_t *e)
{
    uint32_t key = lv_event_get_key(e);
    int t = g_threshold;
    if (key == '+' || key == '=' || key == ';' || key == LV_KEY_UP) {
        t++;
    } else if (key == '-' || key == LV_KEY_DOWN) {
        t--;
    } else {
        return;
    }
    if (t < 3) {
        t = 3;
    } else if (t > 60) {
        t = 60;
    }
    g_threshold = t;
    flick_ui_set_threshold(t);
    update_title();
}

int main(int argc, char **argv)
{
    setvbuf(stdout, NULL, _IOLBF, 0);

    flick_layout_t layout = FLICK_LAYOUT_B;
    flick_mode_t mode = FLICK_MODE_KANA;
    int threshold = 15;
    int zoom = 2;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--layout") == 0 && i + 1 < argc) {
            layout = (argv[++i][0] == 'A' || argv[i][0] == 'a') ? FLICK_LAYOUT_A : FLICK_LAYOUT_B;
        } else if (strcmp(argv[i], "--mode") == 0 && i + 1 < argc) {
            const char *m = argv[++i];
            mode = (m[0] == 'n' || m[0] == 'c' || m[0] == 'C') ? FLICK_MODE_NUM
                   : (m[0] == 'q' || m[0] == 'd' || m[0] == 'D') ? FLICK_MODE_QWERTY
                                                                     : FLICK_MODE_KANA;
        } else if (strcmp(argv[i], "--threshold") == 0 && i + 1 < argc) {
            threshold = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--zoom") == 0 && i + 1 < argc) {
            zoom = atoi(argv[++i]);
        } else {
            fprintf(stderr, "usage: %s [--layout A|B] [--mode kana|num|qwerty] [--threshold N] [--zoom N]\n", argv[0]);
            return 1;
        }
    }

    lv_init();

    lv_display_t *disp = lv_sdl_window_create(SCREEN_W, SCREEN_H);
    lv_sdl_window_set_zoom(disp, zoom);
    lv_sdl_mouse_create();

    /* The generated fonts are const: copy them to attach symbol fallbacks */
    static lv_font_t f14, f20, f28;
    f14 = font_kana_14;
    f14.fallback = &lv_font_montserrat_14;
    f20 = font_kana_20;
    f20.fallback = &lv_font_montserrat_16;
    f28 = font_kana_28;
    f28.fallback = &lv_font_montserrat_24;

    flick_ui_config_t cfg = {
        .font = &f20,
        .font_big = &f28, .font_small = &f14,
        .layout = layout,
        .mode = mode,
        .threshold = threshold,
    };
    flick_ui_create(lv_screen_active(), &cfg);

    /* Tune the threshold from the PC keyboard (simulator only) */
    g_disp = disp;
    g_threshold = threshold;
    lv_indev_t *kbd = lv_sdl_keyboard_create();
    lv_group_t *grp = lv_group_create();
    lv_obj_t *sink = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(sink);
    lv_obj_set_size(sink, 0, 0);
    lv_obj_add_event_cb(sink, key_cb, LV_EVENT_KEY, NULL);
    lv_group_add_obj(grp, sink);
    lv_indev_set_group(kbd, grp);
    update_title();

    while (1) {
        uint32_t ms = lv_timer_handler();
        if (ms > 10) {
            ms = 10;
        }
        usleep(ms * 1000);
    }
    return 0;
}
