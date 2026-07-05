#pragma once
#include <SDL2/SDL.h>

// ---------------------------------------------------------------------------
// LVGL SDL2 port for the Cluster window.
// Provides display flush and input read callbacks.
// ---------------------------------------------------------------------------

// Call once before lv_init()
void lv_port_sdl_init(SDL_Window* window, SDL_Renderer* renderer,
                      int width, int height);

// Called by lv_timer_handler() via registered callbacks — do not call directly.
