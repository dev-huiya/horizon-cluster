#include "lv_port_sdl.h"
#include "lvgl.h"
#include <cstring>
#include <vector>
#include <cstdio>

static SDL_Renderer* g_renderer = nullptr;
static SDL_Texture*  g_texture  = nullptr;
static int           g_width    = 0;
static int           g_height   = 0;

// ---------------------------------------------------------------------------
// Display flush callback
// ---------------------------------------------------------------------------
static void sdl_flush(lv_display_t* disp, const lv_area_t* area, uint8_t* px_map) {
    static uint32_t flushCount = 0;
    ++flushCount;

    if (!g_renderer || !g_texture) {
        if (flushCount % 60 == 1) {
            fprintf(stderr,
                "[FLUSH flush#%u] SKIPPED — renderer=%s texture=%s\n",
                flushCount,
                g_renderer ? "OK" : "NULL",
                g_texture  ? "OK" : "NULL");
            fflush(stderr);
        }
        lv_display_flush_ready(disp);
        return;
    }

    int w = area->x2 - area->x1 + 1;
    int h = area->y2 - area->y1 + 1;

    SDL_Rect rect = { area->x1, area->y1, w, h };
    int rc1 = SDL_UpdateTexture(g_texture, &rect, px_map, w * 4);
    SDL_RenderClear(g_renderer);
    SDL_RenderCopy(g_renderer, g_texture, nullptr, nullptr);
    SDL_RenderPresent(g_renderer);

    if (flushCount % 60 == 1) {
        fprintf(stderr,
            "[FLUSH flush#%u] area=(%d,%d,%d,%d) w=%d h=%d UpdateTexture=%d\n",
            flushCount,
            area->x1, area->y1, area->x2, area->y2,
            w, h, rc1);
        fflush(stderr);
    }

    lv_display_flush_ready(disp);
}

// ---------------------------------------------------------------------------
// Init
// ---------------------------------------------------------------------------
void lv_port_sdl_init(SDL_Window* window, SDL_Renderer* renderer,
                      int width, int height) {
    (void)window;
    g_renderer = renderer;
    g_width    = width;
    g_height   = height;

    // LVGL v9 removed LV_TICK_CUSTOM — must call lv_tick_set_cb() explicitly.
    // SDL_GetTicks() returns ms since SDL_Init(), which is exactly what LVGL needs.
    lv_tick_set_cb((lv_tick_get_cb_t)SDL_GetTicks);

    g_texture = SDL_CreateTexture(renderer,
                                  SDL_PIXELFORMAT_ARGB8888,
                                  SDL_TEXTUREACCESS_STREAMING,
                                  width, height);

    lv_display_t* disp = lv_display_create(width, height);

    // Allocate two draw buffers (1/10 screen each)
    static std::vector<uint8_t> buf1(width * (height / 10) * 4);
    static std::vector<uint8_t> buf2(width * (height / 10) * 4);
    lv_display_set_buffers(disp, buf1.data(), buf2.data(),
                           (uint32_t)buf1.size(),
                           LV_DISPLAY_RENDER_MODE_PARTIAL);

    lv_display_set_flush_cb(disp, sdl_flush);
}
