# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.20)
project(zephyr_lcd_touch_key_sample C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ---- (1) Core: no dependency on LVGL or any OS ----
add_library(flick_core STATIC lib/flick_core/src/flick_core.c)
target_include_directories(flick_core PUBLIC lib/flick_core/include)
target_compile_options(flick_core PRIVATE -Wall -Wextra)

enable_testing()
add_executable(test_core tests/test_core.c)
target_link_libraries(test_core PRIVATE flick_core)
add_test(NAME core COMMAND test_core)

# ---- (2) UI + (3) SDL port ----
option(FLICK_BUILD_SIM "Build the SDL simulator" ON)
if(FLICK_BUILD_SIM)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(SDL2 REQUIRED IMPORTED_TARGET sdl2)

    include(FetchContent)
    # Same LVGL version as the Zephyr module
    set(LV_BUILD_CONF_PATH ${CMAKE_CURRENT_SOURCE_DIR}/include/lv_conf.h CACHE PATH "" FORCE)
    set(CONFIG_LV_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(CONFIG_LV_BUILD_DEMOS OFF CACHE BOOL "" FORCE)
    set(LV_BUILD_INSTALL OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(lvgl
        GIT_REPOSITORY https://github.com/lvgl/lvgl.git
        GIT_TAG v9.6.0
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(lvgl)
    target_include_directories(lvgl PUBLIC ${SDL2_INCLUDE_DIRS})

    add_library(flick_ui STATIC lib/flick_ui/src/flick_ui.c)
    target_include_directories(flick_ui PUBLIC lib/flick_ui/include)
    target_link_libraries(flick_ui PUBLIC flick_core lvgl)
    target_compile_options(flick_ui PRIVATE -Wall -Wextra)

    add_library(flick_fonts STATIC fonts/font_kana_14.c fonts/font_kana_20.c fonts/font_kana_28.c)
    target_link_libraries(flick_fonts PUBLIC lvgl)

    add_executable(flick_sim ports/sdl_sim/main.c)
    target_link_libraries(flick_sim PRIVATE flick_ui flick_fonts lvgl PkgConfig::SDL2)

    # Headless harness (in-memory display + fake pointer)
    add_library(headless STATIC tests/headless.c)
    target_include_directories(headless PUBLIC tests)
    target_link_libraries(headless PUBLIC flick_ui flick_fonts lvgl PkgConfig::SDL2)

    # UI test (drives flicks through the fake pointer)
    add_executable(test_ui tests/test_ui.c)
    target_link_libraries(test_ui PRIVATE headless)
    add_test(NAME ui COMMAND test_ui)

    # Frame writer for the README demo GIF (mise run demo)
    add_executable(demo_gif tools/demo/demo_gif.c)
    target_link_libraries(demo_gif PRIVATE headless)
endif()
