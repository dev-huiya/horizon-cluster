/**
 * lv_conf.h — LVGL 9.x configuration for ESP32-P4 (1424x280 landscape).
 * Included via third_party/lv_conf.h when building with ESP-IDF.
 */

#ifndef LV_CONF_H
#define LV_CONF_H

#include <stdint.h>

#define LV_COLOR_DEPTH 16

#define LV_USE_STDLIB_MALLOC    LV_STDLIB_BUILTIN
#define LV_USE_STDLIB_STRING    LV_STDLIB_BUILTIN
#define LV_USE_STDLIB_SPRINTF   LV_STDLIB_BUILTIN

#define LV_STDINT_INCLUDE       <stdint.h>
#define LV_STDDEF_INCLUDE       <stddef.h>
#define LV_STDBOOL_INCLUDE      <stdbool.h>

#define LV_MEM_SIZE (256U * 1024U)

#define LV_DEF_REFR_PERIOD  16
#define LV_DPI_DEF          130

#define LV_TICK_CUSTOM  1
#if LV_TICK_CUSTOM
    #define LV_TICK_CUSTOM_INCLUDE  "esp_timer.h"
    #define LV_TICK_CUSTOM_SYS_TIME_EXPR ((uint32_t)(esp_timer_get_time() / 1000))
#endif

#define LV_USE_LOG      1
#define LV_LOG_LEVEL    LV_LOG_LEVEL_WARN

#define LV_USE_LABEL    1

#define LV_FONT_MONTSERRAT_20  1
#define LV_FONT_MONTSERRAT_28  1
#define LV_FONT_MONTSERRAT_48  1

#define LV_FONT_DEFAULT &lv_font_montserrat_28

/* Flex layout — used by the telltale icon strip */
#define LV_USE_FLEX 1

#endif /* LV_CONF_H */
