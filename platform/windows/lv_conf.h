/**
 * lv_conf.h — LVGL 9.x configuration for Windows simulator (1424x280 landscape).
 * Referenced via LV_BUILD_CONF_PATH in CMakeLists.txt.
 */

#ifndef LV_CONF_H
#define LV_CONF_H

#include <stdint.h>

/*====================
   COLOR SETTINGS
 *====================*/
#define LV_COLOR_DEPTH 32

/*=========================
   STDLIB WRAPPER SETTINGS
 *=========================*/
#define LV_USE_STDLIB_MALLOC    LV_STDLIB_BUILTIN
#define LV_USE_STDLIB_STRING    LV_STDLIB_BUILTIN
#define LV_USE_STDLIB_SPRINTF   LV_STDLIB_BUILTIN

#define LV_STDINT_INCLUDE       <stdint.h>
#define LV_STDDEF_INCLUDE       <stddef.h>
#define LV_STDBOOL_INCLUDE      <stdbool.h>

#define LV_MEM_SIZE (512U * 1024U)

/*====================
   HAL SETTINGS
 *====================*/
#define LV_DEF_REFR_PERIOD  16      /* ~60Hz */
#define LV_DPI_DEF          130

// LV_TICK_CUSTOM was a LVGL v8 mechanism — it is NOT supported in LVGL v9+.
// The tick source is set via lv_tick_set_cb(SDL_GetTicks) in lv_port_sdl_init().

/*====================
   LOGGING
 *====================*/
#define LV_USE_LOG      1
#define LV_LOG_LEVEL    LV_LOG_LEVEL_WARN

/*====================
   WIDGETS
 *====================*/
#define LV_USE_LABEL    1

/*====================
   FONT USAGE
 *====================*/
#define LV_FONT_MONTSERRAT_20  1
#define LV_FONT_MONTSERRAT_28  1
#define LV_FONT_MONTSERRAT_48  1

#define LV_FONT_DEFAULT &lv_font_montserrat_28

/* Flex layout — used by the telltale icon strip */
#define LV_USE_FLEX 1

#endif /* LV_CONF_H */
