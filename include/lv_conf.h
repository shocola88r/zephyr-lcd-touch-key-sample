/**
 * LVGL 設定（SDL シミュレータ用）
 * ここに書いていない項目は lv_conf_internal.h の既定値になる。
 */
#ifndef LV_CONF_H
#define LV_CONF_H

/* 実機(ST7789)に合わせて RGB565 */
#define LV_COLOR_FORMAT_DEFAULT LV_COLOR_FORMAT_RGB565

#define LV_MEM_SIZE (256 * 1024U)

#define LV_USE_OS LV_OS_NONE

/* SDL ドライバ（pkg-config の cflags は .../include/SDL2 を指すので <SDL.h>） */
#define LV_USE_SDL 1
#define LV_SDL_INCLUDE_PATH <SDL.h>
#define LV_SDL_RENDER_MODE LV_DISPLAY_RENDER_MODE_PARTIAL
#define LV_SDL_DIRECT_EXIT 1

/* 記号(LV_SYMBOL_*)のフォールバック用 */
#define LV_FONT_MONTSERRAT_16 1
#define LV_FONT_MONTSERRAT_24 1
#define LV_FONT_DEFAULT &lv_font_montserrat_16

#define LV_USE_LOG 1
#define LV_LOG_LEVEL LV_LOG_LEVEL_WARN
#define LV_LOG_PRINTF 1

#endif
