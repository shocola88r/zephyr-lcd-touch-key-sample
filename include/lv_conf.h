/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @brief LVGL configuration for the SDL simulator.
 * Anything not set here uses the defaults in lv_conf_internal.h.
 */
#ifndef LV_CONF_H
#define LV_CONF_H

/* RGB565, the same as the ST7789 on the real board */
#define LV_COLOR_FORMAT_DEFAULT LV_COLOR_FORMAT_RGB565

#define LV_MEM_SIZE (256 * 1024U)

#define LV_USE_OS LV_OS_NONE

/* SDL driver (pkg-config cflags point at .../include/SDL2, hence <SDL.h>) */
#define LV_USE_SDL 1
#define LV_SDL_INCLUDE_PATH <SDL.h>
#define LV_SDL_RENDER_MODE LV_DISPLAY_RENDER_MODE_PARTIAL
#define LV_SDL_DIRECT_EXIT 1

/* Fallback fonts for LV_SYMBOL_* */
#define LV_FONT_MONTSERRAT_16 1
#define LV_FONT_MONTSERRAT_24 1
#define LV_FONT_DEFAULT &lv_font_montserrat_16

#define LV_USE_LOG 1
#define LV_LOG_LEVEL LV_LOG_LEVEL_WARN
#define LV_LOG_PRINTF 1

#endif
