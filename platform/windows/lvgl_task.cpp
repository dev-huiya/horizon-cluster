#include "lvgl_task.h"
#include "lv_port_sdl.h"
#include "../../src/ui/cluster_screen.h"
#include "../../src/vehicle/vehicle_state_service.h"
#include <chrono>
#include <thread>

static constexpr int kDisplayW = 1424;
static constexpr int kDisplayH = 280;
static constexpr int kTargetMs = 16;   // ~60Hz

void LvglTaskRun(SDL_Window*        clusterWindow,
                 SDL_Renderer*      clusterRenderer,
                 std::atomic<bool>& running)
{
    lv_init();
    lv_port_sdl_init(clusterWindow, clusterRenderer, kDisplayW, kDisplayH);

    ClusterScreen screen;
    screen.Create();

    using Clock = std::chrono::steady_clock;
    using ms    = std::chrono::milliseconds;

    while (running.load(std::memory_order_relaxed)) {
        auto frameStart = Clock::now();

        // SDL event pump (keyboard quit etc.)
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) {
                running.store(false, std::memory_order_relaxed);
            }
        }

        // Update cluster from latest VehicleState
        uint64_t t0 = static_cast<uint64_t>(
            std::chrono::duration_cast<std::chrono::microseconds>(
                Clock::now().time_since_epoch()).count());

        screen.Update(VehicleStateService::Instance().GetState());
        uint32_t lvgl_us = lv_timer_handler();
        (void)lvgl_us;

        uint64_t t1 = static_cast<uint64_t>(
            std::chrono::duration_cast<std::chrono::microseconds>(
                Clock::now().time_since_epoch()).count());
        VehicleStateService::Instance().MutableStats().lvgl_us =
            static_cast<uint32_t>(t1 - t0);

        // Sleep for remainder of 16ms frame
        auto elapsed = std::chrono::duration_cast<ms>(Clock::now() - frameStart).count();
        if (elapsed < kTargetMs) {
            std::this_thread::sleep_for(ms(kTargetMs - elapsed));
        }
    }
}
