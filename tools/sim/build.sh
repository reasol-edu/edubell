#!/bin/sh
# Compila LVGL (una sola vez) para el simulador de la UI en el PC. uso: tools/sim/build.sh [clean]
# Requiere clang y haber compilado antes el firmware (pio run) para tener LVGL en .pio/libdeps.
set -e
HERE=$(cd "$(dirname "$0")" && pwd); P=$(cd "$HERE/../.." && pwd)
export LVGL_DIR=${LVGL_DIR:-$P/.pio/libdeps/esp32-8048S070C/lvgl}
[ -d "$LVGL_DIR/src" ] || { echo "No encuentro LVGL en $LVGL_DIR: ejecuta antes 'pio run'"; exit 1; }
[ "$1" = clean ] && rm -rf "$HERE/obj" "$HERE/mock" "$HERE/out"
mkdir -p "$HERE/obj" "$HERE/mock" "$HERE/out"
# lv_conf del simulador: el del firmware, con malloc de C (sin el pool en PSRAM)
sed -e 's/LV_STDLIB_BUILTIN/LV_STDLIB_CLIB/' -e '/LV_MEM_SIZE/d' -e '/LV_MEM_POOL/d' "$P/include/lv_conf.h" > "$HERE/mock/lv_conf.h"
if [ -z "$(ls "$HERE/obj"/*.o 2>/dev/null)" ]; then
  echo "Compilando LVGL (solo la primera vez)..."
  { find "$LVGL_DIR/src" -name '*.c' | grep -Ev '/(drivers|libs)/|/draw/(vg_lite|nxp|nema_gfx|renesas|eve|espressif|dma2d|opengles|sdl)/|/draw/convert/helium|/draw/sw/blend/(neon|helium|riscv_v)|/osal/(lv_cmsis|lv_freertos|lv_linux|lv_mqx|lv_pthread|lv_rtthread|lv_sdl2|lv_windows)|/others/(file_explorer|fragment|translation)|/draw/sw/lv_draw_sw_(helium|neon)'
    find "$LVGL_DIR/src/libs/tiny_ttf" -name '*.c'
    ls "$P"/src/font_ui.c; } | xargs -P 8 -n 1 "$HERE/cc1.sh"
  [ -f "$HERE/obj/build_fail.txt" ] && { echo "Fallos al compilar LVGL:"; cat "$HERE/obj/build_fail.txt"; exit 1; }
fi
echo "LVGL listo"
