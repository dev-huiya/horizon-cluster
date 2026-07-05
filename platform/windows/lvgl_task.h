#pragma once
#include <SDL2/SDL.h>
#include <atomic>

// ---------------------------------------------------------------------------
// LvglTask — Cluster LVGL window.
// All SDL and LVGL calls must occur on the thread that created the renderer
// (SDL requirement on Windows).
//
// Usage (integrated main loop):
//   LvglTaskInit(win, ren, w, h);
//   while (running) { LvglTaskTick(running); }
//
// Usage (standalone loop, legacy):
//   LvglTaskRun(win, ren, running);   // blocks until !running
// ---------------------------------------------------------------------------

// Initialise LVGL and the SDL port.  Call once on the rendering thread.
void LvglTaskInit(SDL_Window*   clusterWindow,
                  SDL_Renderer* clusterRenderer,
                  int           width,
                  int           height);

// Execute one LVGL frame (~16 ms budget). Returns false when running==false.
bool LvglTaskTick(std::atomic<bool>& running);

// Convenience wrapper: init + blocking loop.
void LvglTaskRun(SDL_Window*        clusterWindow,
                 SDL_Renderer*      clusterRenderer,
                 std::atomic<bool>& running);
