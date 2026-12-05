# zephyr-lcd-touch-key-sample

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
fonts/             Kana subset fonts generated with lv_font_conv (14/20/28 px).
tests/             Core unit tests, headless UI tests, and the headless harness
                   (in-memory display + fake pointer) they share.
tools/demo/        Records the README demo GIF using the same harness.
include/lv_conf.h  LVGL configuration. LVGL v9.2.2 is fetched by CMake FetchContent.
```

Porting to a new platform only means writing layer (3): display flush, touch input, and tick.

## Fonts

`mise run font` downloads Noto Sans JP and generates fonts that contain only the characters listed in `tools/gen_fonts.sh`. To use more characters, edit that script and run it again.

The generated fonts are derived from Noto Sans JP and are distributed under the SIL Open Font License 1.1. See [fonts/LICENSE-NotoSansJP-OFL.txt](fonts/LICENSE-NotoSansJP-OFL.txt).

## Roadmap

1. **SDL simulator** (done): kana flick, numeric keypad, QWERTY, switchable A/B layouts, automated tests.
2. **Zephyr RTOS on the real board** (next):
   - Set up the Zephyr environment (`west`, Zephyr SDK, `west blobs fetch hal_espressif`).
   - Write a devicetree overlay or a custom board definition for ESP32-S3-Touch-LCD-2.8. Zephyr has no official board for it; the 1.28" round variant `esp32s3_touch_lcd_1_28` is a useful reference.
   - Bring up the ST7789 display (`sitronix,st7789v` over MIPI DBI/SPI) in landscape with LVGL.
   - Write a CST328 touch driver for Zephyr's input subsystem. No upstream driver was found; the ESP-IDF and ESPHome implementations can serve as references. Map the touch coordinates to the rotated display (swap-xy / invert).
   - Add `ports/zephyr/` and reuse `flick_core` and `flick_ui` unchanged.
   - Tune the flick threshold with real fingers.
3. **Possible later work:** Zephyr `native_sim` (Linux or Docker only, not native macOS), other MCUs, kana-to-kanji conversion.
