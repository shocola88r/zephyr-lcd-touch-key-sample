#!/bin/sh
# lv_font_conv でかな・記号だけのサブセットフォントを生成する
set -eu
cd "$(dirname "$0")/.."

SRC=tools/fonts/NotoSansJP-Regular.otf
OUT=fonts

# ASCII / 全角空白、。 / 「」 / ひらがな / ゛゜ / カタカナ / ー / ！？ / … / →
RANGES="0x20-0x7E,0x3000-0x3002,0x300C-0x300D,0x3041-0x3096,0x309B-0x309C,0x30A1-0x30FA,0x30FC,0xFF01,0xFF1F,0x2026,0x2192"
# UI ラベルで使う漢字
SYMBOLS="空白改行小"

mkdir -p "$OUT"
for size in 14 20 28; do
  lv_font_conv --font "$SRC" -r "$RANGES" --symbols "$SYMBOLS" \
    --size "$size" --bpp 4 --format lvgl --no-compress \
    --lv-include lvgl.h --lv-font-name "font_kana_${size}" \
    -o "$OUT/font_kana_${size}.c"
  echo "generated $OUT/font_kana_${size}.c"
done
