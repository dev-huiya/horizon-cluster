#include "lvgl_task.h"
#include "lv_port_sdl.h"
#include "../../src/ui/cluster_screen.h"
#include "../../src/vehicle/vehicle_state_service.h"
#include <chrono>
#include <thread>
#include <cstdio>

static constexpr int kDisplayW = 1424;
static constexpr int kDisplayH = 280;
static constexpr int kTargetMs = 16;   // ~60Hz

static ClusterScreen* g_screen = nullptr;
static ClusterScreen  g_screenStorage;

void LvglTaskInit(SDL_Window*   clusterWindow,
                  SDL_Renderer* clusterRenderer,
                  int           width,
                  int           height)
{
    lv_init();
    lv_port_sdl_init(clusterWindow, clusterRenderer, width, height);
    g_screen = &g_screenStorage;
    g_screen->Create();
}

bool LvglTaskTick(std::atomic<bool>& running)
{
    using Clock = std::chrono::steady_clock;
    using ms    = std::chrono::milliseconds;

    if (!running.load(std::memory_order_relaxed)) return false;

    static uint32_t frameCount = 0;
    ++frameCount;

    auto frameStart = Clock::now();

    uint64_t t0 = static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::microseconds>(
            Clock::now().time_since_epoch()).count());

    const VehicleState& state = VehicleStateService::Instance().GetState();
    g_screen->Update(state);
    uint32_t lvgl_next_ms = lv_timer_handler();

    uint64_t t1 = static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::microseconds>(
            Clock::now().time_since_epoch()).count());
    VehicleStateService::Instance().MutableStats().lvgl_us =
        static_cast<uint32_t>(t1 - t0);

    // Log every ~60 frames (~1 s)
    if (frameCount % 60 == 1) {
        fprintf(stderr,
            "[LVGL  frame#%u] speedValid=%d speed=%.1f gearValid=%d gear=%d"
            " ptBus=%d vhBus=%d  lv_next=%ums  frameUs=%llu\n",
            frameCount,
            state.speedValid, state.speed,
            state.gearValid, (int)state.gear,
            state.ptBusAlive, state.vhBusAlive,
            lvgl_next_ms,
            (unsigned long long)(t1 - t0));
        fflush(stderr);
    }

    auto elapsed = std::chrono::duration_cast<ms>(Clock::now() - frameStart).count();
    if (elapsed < kTargetMs) {
        std::this_thread::sleep_for(ms(kTargetMs - elapsed));
    }
    return true;
}

void LvglTaskRun(SDL_Window*        clusterWindow,
                 SDL_Renderer*      clusterRenderer,
                 std::atomic<bool>& running)
{
    LvglTaskInit(clusterWindow, clusterRenderer, kDisplayW, kDisplayH);
    while (LvglTaskTick(running)) {}
}
