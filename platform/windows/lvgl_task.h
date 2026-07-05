#pragma once
#include <SDL2/SDL.h>
#include <atomic>

// ---------------------------------------------------------------------------
// LvglTask — 60Hz loop for the Cluster LVGL window.
// Runs on the main thread (SDL requirement on Windows).
// ---------------------------------------------------------------------------

void LvglTaskRun(SDL_Window*        clusterWindow,
                 SDL_Renderer*      clusterRenderer,
                 std::atomic<bool>& running);
