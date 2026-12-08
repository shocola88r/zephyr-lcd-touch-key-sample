# SPDX-License-Identifier: Apache-2.0

# Out-of-tree drivers provided by this repository as a Zephyr module
if(CONFIG_INPUT_CST3XX)
  zephyr_library_named(input_cst3xx)
  zephyr_library_sources(${ZEPHYR_CURRENT_MODULE_DIR}/drivers/input/input_cst3xx.c)
endif()
