/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @brief Records the README demo: plays a scripted session headlessly and writes
 * numbered PPM frames at 20 fps (ffmpeg turns them into a GIF; see
 * `mise run demo`). A translucent circle marks the finger while pressed.
 *   ./build/demo_gif <output directory>
 */
#include "headless.h"

#include <stdio.h>

#define FRAME_MS 50
#define FINGER_R 11

static const char *out_dir;
static int frame_no;
static uint32_t next_frame_ms;

/** Writes the current screen as the next PPM frame, marking the finger. */
static void write_frame(void)
{
    char path[512];
    snprintf(path, sizeof(path), "%s/frame_%04d.ppm", out_dir, frame_no++);
    FILE *f = fopen(path, "wb");
    if (!f) {
        return;
    }
    lv_point_t p;
    bool down = hl_pointer(&p);

    fprintf(f, "P6\n%d %d\n255\n", HL_W, HL_H);
    for (int y = 0; y < HL_H; y++) {
        for (int x = 0; x < HL_W; x++) {
            uint8_t rgb[3];
            hl_pixel_rgb(x, y, rgb);
            if (down) {
                int dx = x - p.x, dy = y - p.y;
                int d2 = dx * dx + dy * dy;
                if (d2 <= FINGER_R * FINGER_R) {
                    /* finger: translucent red with a darker rim */
                    int a = d2 >= (FINGER_R - 2) * (FINGER_R - 2) ? 200 : 130;
                    const uint8_t fc[3] = {229, 57, 53};
                    for (int c = 0; c < 3; c++) {
                        rgb[c] = (uint8_t)((rgb[c] * (255 - a) + fc[c] * a) / 255);
                    }
                }
            }
            fwrite(rgb, 1, 3, f);
        }
    }
    fclose(f);
}

/**
 * @brief Harness hook: writes a frame every FRAME_MS milliseconds.
 *
 * @param now_ms Current fake time in milliseconds.
 */
static void frame_hook(uint32_t now_ms)
{
    if (now_ms >= next_frame_ms) {
        next_frame_ms = now_ms + FRAME_MS;
        write_frame();
    }
}

static void pause_ms(uint32_t ms)
{
    hl_run(ms);
}

int main(int argc, char **argv)
{
    if (argc < 2) {
        fprintf(stderr, "usage: %s <out_dir>\n", argv[0]);
        return 1;
    }
    out_dir = argv[1];

    hl_init(FLICK_LAYOUT_B, FLICK_MODE_KANA);
    /* Move slowly enough for viewers to follow */
    hl_set_motion(6, 40, 220);
    hl_set_frame_hook(frame_hook);
    pause_ms(600);

    /* Kana (layout B): こんにちは。 */
    hl_flick("か", 0, 32);   /* こ */
    pause_ms(250);
    hl_flick("わ", 0, -32);  /* ん */
    pause_ms(250);
    hl_flick("な", -32, 0);  /* に */
    pause_ms(250);
    hl_flick("た", -32, 0);  /* ち */
    pause_ms(250);
    hl_tap("は");            /* は */
    pause_ms(250);
    hl_flick("、。?!", -32, 0); /* 。 */
    pause_ms(600);

    /* ゛ */
    hl_tap(LV_SYMBOL_NEW_LINE);
    pause_ms(200);
    hl_flick("た", 32, 0);   /* て */
    pause_ms(250);
    hl_tap("゛゜小");        /* で */
    pause_ms(250);
    hl_flick("さ", 0, -32);  /* す */
    pause_ms(800);

    /* Switch to layout A */
    hl_tap("→A");
    pause_ms(800);

    /* C: numeric */
    hl_tap(LV_SYMBOL_NEW_LINE);
    pause_ms(200);
    hl_tap("123");
    pause_ms(500);
    hl_tap("2");
    hl_tap("0");
    hl_tap("2");
    hl_tap("6");
    pause_ms(200);
    hl_flick("0", 0, -32);   /* + */
    pause_ms(200);
    hl_tap("1");
    pause_ms(800);

    /* D: QWERTY */
    hl_tap("ABC");
    pause_ms(500);
    hl_tap(LV_SYMBOL_UP);
    pause_ms(200);
    hl_tap("H");
    pause_ms(150);
    hl_tap("i");
    pause_ms(200);
    hl_flick(".,?!", 32, 0); /* ! */
    pause_ms(800);

    /* Back to kana (still layout A) */
    hl_tap("あいう");
    pause_ms(1500);

    printf("wrote %d frames (%s), text=\"%s\"\n", frame_no, out_dir, hl_text());
    return hl_errors() ? 1 : 0;
}
