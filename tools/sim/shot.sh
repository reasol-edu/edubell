#!/bin/sh
# uso: tools/sim/shot.sh <escena> [salida.png]   (las escenas están en harness.cpp)
set -e
HERE=$(cd "$(dirname "$0")" && pwd); P=$(cd "$HERE/../.." && pwd)
LVGL_DIR=${LVGL_DIR:-$P/.pio/libdeps/esp32-8048S070C/lvgl}
"$HERE/build.sh" >/dev/null
cd "$HERE"
SRC="$P/src"
VER=$(sed -n 's/^#define EDUBELL_VERSION "\(.*\)"/\1/p' "$P/include/version.h")
clang++ -std=gnu++17 -O1 -w -DLV_CONF_INCLUDE_SIMPLE -DEDUBELL_SIM -DFW_ENV_NAME="\"esp32-8048S070C\"" -DEDUBELL_VERSION="\"${VER:-dev}\"" -Ishim -Imock -I. -I"$P/include" \
  -I"$LVGL_DIR" -I"$LVGL_DIR/include" -I"$LVGL_DIR/include/lvgl" \
  harness.cpp stubs.cpp "$SRC/model.cpp" "$SRC/i18n.cpp" "$SRC/scheduler.cpp" "$SRC/ui_common.cpp" "$SRC/ui_main.cpp" \
  "$SRC/ui_settings.cpp" "$SRC/ui_bells.cpp" "$SRC/ui_programs.cpp" "$SRC/ui_wifi.cpp" "$SRC/ui_updates.cpp" obj/*.o -o out/preview
OUT=${2:-$HERE/out/$1.png}
./out/preview "$1" out/tmp.ppm
python3 -I -c "
from PIL import Image; Image.open('out/tmp.ppm').save('$OUT'); print('$OUT')"
