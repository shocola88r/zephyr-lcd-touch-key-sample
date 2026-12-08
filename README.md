# zephyr-lcd-touch-key-sample

[![CI](https://github.com/shocola88r/zephyr-lcd-touch-key-sample/actions/workflows/ci.yml/badge.svg)](https://github.com/shocola88r/zephyr-lcd-touch-key-sample/actions/workflows/ci.yml)

A Japanese flick-input keyboard sample built with [LVGL](https://lvgl.io/).

- **Target hardware:** Waveshare ESP32-S3-Touch-LCD-2.8 in landscape (320×240, ST7789 display, CST328 capacitive touch).
- **Current stage:** an SDL simulator on the PC.
- **Goal:** run the same UI code on Zephyr RTOS on the real board (see [Roadmap](#roadmap)).

<p align="center">
  <img src="docs/demo.gif" width="480" alt="Demo: typing こんにちは。です with kana flicks in layout B, switching to layout A, entering 2026+1 on the numeric keypad, and Hi! on QWERTY">
</p>

The red circle marks the finger position. The GIF is rendered headlessly from the real UI code with `mise run demo`.

## Quick start

Tools are managed with [mise](https://mise.jdx.dev/). SDL2, pkgconf, and ffmpeg come from Homebrew.

```sh
mise install          # cmake / ninja / node / lv_font_conv
mise run setup:brew   # SDL2 (sdl2-compat), pkgconf, and ffmpeg via Homebrew
mise run sim          # build and launch the simulator
mise run test         # core unit tests + headless UI tests
mise run demo         # regenerate docs/demo.gif (needs ffmpeg)
```

### Simulator options

```sh
./build/flick_sim --layout A        # A: keyboard at the bottom, B: keyboard on the right (default)
./build/flick_sim --mode qwerty     # kana (default) / num / qwerty
./build/flick_sim --threshold 12    # flick distance in px (default 15)
./build/flick_sim --zoom 3          # window scale (default 2)
```

While the simulator is running:

- Press `+` / `-` (or Up / Down) to change the flick threshold. The current value is shown in the window title.
- Each flick is logged to stdout with its movement and the detected direction, e.g. `flick dx= -23 dy= 4 -> L い`.

`./build/test_ui <dir>` runs the UI test and also writes BMP screenshots taken mid-flick to `<dir>`.

## Zephyr on the real board

The same `flick_core` and `flick_ui` code runs on Zephyr RTOS v4.5.0 (LVGL 9.6.0, the same version as the simulator).

```sh
mise run setup:brew      # also installs dtc
mise run zephyr:setup    # ~/zephyrproject (ESP32 + LVGL modules only) and the ESP32-S3 toolchain
mise run zephyr:build    # build into build-zephyr/
mise run zephyr:flash    # flash over USB
mise run zephyr:monitor  # serial log
```

`zephyr:setup` keeps the workspace small: it fetches only `hal_espressif` and `lvgl` (shallow clones) and only the `xtensa-espressif_esp32s3` toolchain. The workspace takes about 2.0 GB and the toolchain about 0.9 GB.

### Board support in this repository

Zephyr has no upstream board for ESP32-S3-Touch-LCD-2.8, so this repository is also a Zephyr module (`zephyr/module.yml`) that provides:

- `boards/waveshare/esp32s3_touch_lcd_2_8/`: the board definition, used as `esp32s3_touch_lcd_2_8/esp32s3/procpu`. It sets 16 MB flash and 8 MB PSRAM, and puts the console on the native USB serial.
- `drivers/input/input_cst3xx.c`: a touch driver for both board versions. V1 boards use the CST328 (I2C 0x1A), and V2 boards, shipped since June 2026, use the CST3530 (0x58). The driver resets the controller and uses whichever chip answers.

| Function | Pins |
|---|---|
| LCD ST7789 (SPI3) | MOSI 45, SCLK 40, CS 42, DC 41, RST 39, backlight 5 |
| Touch (I2C1, 400 kHz) | SDA 1, SCL 3, INT 4, RST 2 |

The pins come from the Waveshare ESP-IDF demo. The panel is 240×320 portrait. It is rotated to landscape with the ST7789 MADCTL value (`mdac = <0xa8>`, MY | MV | BGR), and touch coordinates are rotated to match with `swapped-x-y` and `inverted-y`. Zephyr applies the inversion before the swap, so `inverted-y` flips the landscape X axis.

**Status:** tested on a V2 board (CST3530 detected at 0x58). The display orientation and touch mapping match, and kana, numeric, and QWERTY input work, including flicks in all four directions.

## 3D-printed case

<p align="center"><img src="docs/case_preview.png" width="720" alt="Case preview: tray with USB-C and connector openings on the short side, button and TF card openings on the long side, four screw holes in the floor"></p>

`hardware/case/` contains a one-piece tray for the board. Print `case.stl` directly, or edit `case.step` in a CAD tool. Both are generated from `case.py` (CadQuery) with `mise run case`, and the parameters at the top of the script (clearance, wall, floor thickness, optional openings) can be changed.

- **Outside size:** 55.1 × 77.7 × 12.4 mm. The wall ends flush with the touch glass.
- **Mounting:** the board's four M2.5 standoffs sit on the floor. Fasten them from below with four **M2.5 × 4 mm** pan-head screws (counterbored holes). Do not use 5 mm or longer: the tip reaches the PCB.
- **Openings:**
  - USB-C, sized for a normal cable plug, so power and flashing keep working.
  - The UART and I2C connectors.
  - BOOT / RESET / PWR (press with a pin).
  - The TF card slot.
  - The volume trimmer, through the floor.
- **Printing:** floor down, no supports. 0.2 mm layers in PLA or PETG work.

All positions come from Waveshare's 3D model of the board (not included in this repository). With that model, the board's 451 solids do not intersect the case, and a USB-C plug (8.25 × 2.4 mm metal, 12 × 6.5 mm overmold) fits without touching it. The case has been printed and assembled with M2.5 × 4 mm screws. If the fit is tight on your printer, increase `CLEARANCE` in `case.py`.

## Layouts and input modes

Layout and input mode are switched independently.

- **Layout A:** text area on top, keyboard at the bottom (320×160).
- **Layout B:** text area on the left, keyboard on the right (about 213×240).

| Mode | Mode key label | Layout |
|---|---|---|
| Kana | `123` (switches to Numeric) | A / B |
| C: Numeric keypad | `ABC` (switches to QWERTY) | A / B |
| D: QWERTY | `あいう` (switches to Kana) | Always A |

In QWERTY mode the keyboard is always shown in layout A, because layout B is too narrow for 10 columns. Your A/B choice is kept and comes back when you switch to Kana or Numeric.

### Kana

| | | | | |
|---|---|---|---|---|
| →B / →A | あ | か | さ | ⌫ |
| ← | た | な | は | → |
| カナ / かな | ま | や | ら | 空白 (space) |
| 123 | ゛゜小 | わ | 、。?! | ↵ |

- **Flick directions:** center / left / up / right / down map to the あ / い / う / え / お columns.
- **Keys with special assignments:**
  - `や`: 「 ゆ 」 よ
  - `わ`: を ん ー
  - `、。`: 。 ？ ！ …
- **`゛゜小`:** cycles the character before the cursor, for example は→ば→ぱ→は or つ→っ→づ→つ.
- **`カナ` / `かな`:** switches between hiragana and katakana.

### C: Numeric keypad

| | | | | |
|---|---|---|---|---|
| →B / →A | 1 | 2 | 3 | ⌫ |
| ← | 4 | 5 | 6 | → |
| CLR | 7 | 8 | 9 | space |
| ABC | ()[] | 0 | .,: | ↵ |

Some keys give symbols when flicked:

| Key | Center | Left | Up | Right | Down |
|---|---|---|---|---|---|
| `0` | `0` | `-` | `+` | `*` | `/` |
| `()[]` | `(` | `<` | `[` | `)` | `]` |
| `.,:` | `.` | `,` | `:` | `%` | `#` |

### D: QWERTY

```
 q w e r t y u i o p        <- flick up for 1-0
  a s d f g h j k l
 ⇧  z x c v b n m  ⌫
あいう ←  [ space ]  → .,?! ↵
```

- **Shift (`⇧`):** tap once for one uppercase letter, twice to lock, a third time to release.
- **Key preview:** while a key is held, an enlarged preview appears above it.

## Architecture

The code is split into three layers so it can move to other MCUs and RTOSes.

```
lib/flick_core/    (1) Core, plain C99: key tables, flick direction detection,
                       ゛゜小 cycling, kana/katakana and case conversion, UTF-8 helpers.
                       No dependency on LVGL or any OS.
lib/flick_ui/      (2) UI, depends only on LVGL: layouts A/B, input modes, flick guide.
ports/sdl_sim/     (3) Port layer for the SDL simulator.
ports/zephyr/      (3) Port layer for Zephyr (ESP32-S3-Touch-LCD-2.8).
boards/, drivers/, dts/, zephyr/
                   Zephyr module: board definition and the CST3xx touch driver.
fonts/             Kana subset fonts generated with lv_font_conv (14/20/28 px).
tests/             Core unit tests, headless UI tests, and the headless harness
                   (in-memory display + fake pointer) they share.
tools/demo/        Records the README demo GIF using the same harness.
hardware/case/     3D-printable case (CadQuery source, STL, STEP).
include/lv_conf.h  LVGL configuration. LVGL v9.6.0 is fetched by CMake FetchContent.
```

Porting to a new platform only means writing layer (3): display flush, touch input, and tick.

## Fonts

`mise run font` downloads Noto Sans JP and generates fonts that contain only the characters listed in `tools/gen_fonts.sh`. To use more characters, edit that script and run it again.

The generated fonts are derived from Noto Sans JP and are distributed under the SIL Open Font License 1.1. See [fonts/LICENSE-NotoSansJP-OFL.txt](fonts/LICENSE-NotoSansJP-OFL.txt).

## Roadmap

1. **SDL simulator** (done): kana flick, numeric keypad, QWERTY, switchable A/B layouts, automated tests.
2. **Zephyr RTOS on the real board** (in progress):
   - [x] Zephyr workspace and toolchain via `mise run zephyr:setup`.
   - [x] Board definition for ESP32-S3-Touch-LCD-2.8.
   - [x] ST7789 display (`sitronix,st7789v` over MIPI DBI/SPI) in landscape with LVGL.
   - [x] CST328 / CST3530 touch driver with auto-detection.
   - [x] `ports/zephyr/` reusing `flick_core` and `flick_ui` unchanged.
   - [x] Check the display rotation and touch mapping on the board (V2).
   - [ ] Tune the flick threshold with real fingers.
3. **Possible later work:** Zephyr `native_sim` (Linux or Docker only, not native macOS), other MCUs, kana-to-kanji conversion.

## License

Licensed under the [Apache License 2.0](LICENSE), except for the following:

- **Generated fonts:** `fonts/font_kana_*.c` are derived from Noto Sans JP and are under the SIL Open Font License 1.1 ([fonts/LICENSE-NotoSansJP-OFL.txt](fonts/LICENSE-NotoSansJP-OFL.txt)).
- **Fetched at build time, not included in this repository:** LVGL (MIT) and Zephyr (Apache-2.0).
