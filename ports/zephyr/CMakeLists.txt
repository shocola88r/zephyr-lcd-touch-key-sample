# SPDX-License-Identifier: Apache-2.0
cmake_minimum_required(VERSION 3.20.0)

get_filename_component(REPO_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../.. ABSOLUTE)

# Add this repository as a Zephyr module (board definition, CST3xx driver)
list(APPEND ZEPHYR_EXTRA_MODULES ${REPO_ROOT})

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(flick_zephyr C)

target_sources(app PRIVATE
  src/main.c
  ${REPO_ROOT}/lib/flick_core/src/flick_core.c
  ${REPO_ROOT}/lib/flick_ui/src/flick_ui.c
  ${REPO_ROOT}/fonts/font_kana_14.c
  ${REPO_ROOT}/fonts/font_kana_20.c
  ${REPO_ROOT}/fonts/font_kana_28.c
)
target_include_directories(app PRIVATE
  ${REPO_ROOT}/lib/flick_core/include
  ${REPO_ROOT}/lib/flick_ui/include
)
