#ifndef LV_CONF_H
#define LV_CONF_H

#define LV_COLOR_DEPTH 16

/* Heap de LVGL en PSRAM: con malloc() las asignaciones pequeñas (<4 KB) caen en la
   RAM interna y la agotan (fallo de fopen/abort en lock_init_generic). */
#define LV_USE_STDLIB_MALLOC  LV_STDLIB_BUILTIN
#define LV_MEM_SIZE (1024 * 1024)
#define LV_MEM_POOL_INCLUDE "esp_heap_caps.h"
#define LV_MEM_POOL_ALLOC(size) heap_caps_malloc(size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)
#define LV_USE_STDLIB_STRING  LV_STDLIB_CLIB
#define LV_USE_STDLIB_SPRINTF LV_STDLIB_CLIB

#define LV_USE_OS LV_OS_NONE
#define LV_DEF_REFR_PERIOD 16
#define LV_DPI_DEF 130

#define LV_USE_LOG 0
#define LV_USE_ASSERT_NULL 1

/* Fuentes integradas: sólo se usan como fallback para los símbolos LV_SYMBOL_* */
#define LV_FONT_MONTSERRAT_16 1
#define LV_FONT_MONTSERRAT_20 1
#define LV_FONT_MONTSERRAT_28 1
#define LV_FONT_DEFAULT &lv_font_montserrat_20

/* Fuente TTF incrustada (acentos, ñ, etc.) */
#define LV_USE_TINY_TTF 1
#define LV_TINY_TTF_FILE_SUPPORT 0

#define LV_USE_KEYBOARD 1
#define LV_USE_ROLLER 1
#define LV_USE_DROPDOWN 1
#define LV_USE_SWITCH 1
#define LV_USE_TEXTAREA 1
#define LV_USE_MSGBOX 1
#define LV_USE_SPINNER 1
#define LV_USE_BAR 1
#define LV_USE_SLIDER 1
#define LV_USE_LIST 1
#define LV_USE_TABVIEW 0
#define LV_USE_CHART 0
#define LV_USE_CALENDAR 0

#define LV_USE_DEMO_WIDGETS 0

#endif
