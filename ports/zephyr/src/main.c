/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @brief Zephyr port: Waveshare ESP32-S3-Touch-LCD-2.8
 * The display and touch are set up by Zephyr's LVGL module and the devicetree.
 */
#include "flick_ui.h"

#include <lvgl.h>
#include <zephyr/device.h>
#include <zephyr/drivers/display.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(app, LOG_LEVEL_INF);

LV_FONT_DECLARE(font_kana_14);
LV_FONT_DECLARE(font_kana_20);
LV_FONT_DECLARE(font_kana_28);

int main(void)
{
    const struct device *display = DEVICE_DT_GET(DT_CHOSEN(zephyr_display));

    if (!device_is_ready(display)) {
        LOG_ERR("display %s not ready", display->name);
        return 0;
    }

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
        .font_big = &f28,
        .font_small = &f14,
        .layout = FLICK_LAYOUT_B,
        .mode = FLICK_MODE_KANA,
        .threshold = 15,
    };
    flick_ui_create(lv_screen_active(), &cfg);
    lv_timer_handler();
    display_blanking_off(display);
    LOG_INF("flick keyboard ready");

    while (1) {
        uint32_t ms = lv_timer_handler();
        k_msleep(MIN(ms, 10));
    }
    return 0;
}
