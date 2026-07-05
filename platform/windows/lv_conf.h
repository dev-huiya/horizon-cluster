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

#define LV_TICK_CUSTOM  1
#if LV_TICK_CUSTOM
    #define LV_TICK_CUSTOM_INCLUDE  <SDL2/SDL.h>
    #define LV_TICK_CUSTOM_SYS_TIME_EXPR  (SDL_GetTicks())
#endif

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

#endif /* LV_CONF_H */
