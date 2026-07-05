/**
 * lv_conf.h — LVGL 9.x configuration for Windows simulator.
 * Copy this file to third_party/lvgl/lv_conf.h (done by CMake automatically).
 */

#if 0  /* Set this to "1" to enable the content of the file */
#error "This file must not be included directly. Copy it to third_party/lvgl/lv_conf.h"
#endif

#ifndef LV_CONF_H
#define LV_CONF_H

#include <stdint.h>

/* Cluster display resolution: 1424x280 landscape strip */
#define LV_HOR_RES_MAX  1424
#define LV_VER_RES_MAX  280

/* Color depth: 32-bit for SDL */
#define LV_COLOR_DEPTH  32

/* Enable Montserrat fonts used by cluster_screen.cpp */
#define LV_FONT_MONTSERRAT_20  1
#define LV_FONT_MONTSERRAT_28  1
#define LV_FONT_MONTSERRAT_48  1

/* Enable lv_tick_get() */
#define LV_TICK_CUSTOM  1
#if LV_TICK_CUSTOM
    #define LV_TICK_CUSTOM_INCLUDE  <SDL2/SDL.h>
    #define LV_TICK_CUSTOM_SYS_TIME_EXPR  (SDL_GetTicks())
#endif

/* Memory */
#define LV_MEM_SIZE  (512U * 1024U)  /* 512 KB */

/* Log */
#define LV_USE_LOG  1
#define LV_LOG_LEVEL  LV_LOG_LEVEL_WARN

/* Widgets needed */
#define LV_USE_LABEL   1
#define LV_USE_OBJ     1

#endif /* LV_CONF_H */
