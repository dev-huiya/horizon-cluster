#include <SDL2/SDL.h>
#include "imgui.h"
#include "imgui_impl_sdl2.h"
#include "imgui_impl_sdlrenderer2.h"

#include "core/decode_task.h"
#include "lvgl_task.h"
#include "virtual_vehicle/virtual_vehicle.h"
#include "virtual_vehicle/can_source_task.h"
#include "imgui_controller/mock_controller.h"
#include "imgui_controller/signal_monitor.h"
#include "scenarios/scenario_base.h"
#include "../../src/can/can_queue.h"
#include "../../src/can/can_frame.h"
#include "../../src/can/generated/signal_cache.h"
#include "../../src/vehicle/vehicle_state_service.h"

#include <atomic>
#include <thread>
#include <memory>

// Factory declarations (defined in scenario .cpp files)
std::unique_ptr<ScenarioBase> MakeScenarioNormalDrive();
std::unique_ptr<ScenarioBase> MakeScenarioAPDemo();

// ---------------------------------------------------------------------------
// Windows layout
//   Window 1 (Cluster): 1424 × 280  — LVGL
//   Window 2 (Mock):    480 × 1200  — ImGui (positioned to the right)
// ---------------------------------------------------------------------------

static constexpr int kClusterW = 1424;
static constexpr int kClusterH = 280;
static constexpr int kMockW    = 480;
static constexpr int kMockH    = 1200;

int main(int /*argc*/, char** /*argv*/) {
    // --- Shared state ---
    CanQueue<PtFrame, 128> ptQueue;
    CanQueue<VhFrame, 256> vhQueue;
    SignalCache             cache{};
    std::atomic<bool>       running{true};

    // --- Virtual vehicle ---
    VirtualVehicle vv(ptQueue, vhQueue);

    // --- Threads ---
    std::thread decodeThread([&] {
        DecodeTaskRun(ptQueue, vhQueue, cache, running);
    });
    std::thread canSrcThread([&] {
        CanSourceTaskRun(vv, running);
    });

    // --- SDL init ---
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
        SDL_Log("SDL_Init error: %s", SDL_GetError());
        return 1;
    }

    // Cluster window (LVGL)
    SDL_Window*   clusterWin = SDL_CreateWindow(
        "Tesla Cluster — V1",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        kClusterW, kClusterH, SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    // No vsync here: the mock renderer's vsync already paces the loop to ~60Hz.
    // Two vsync-gated presents per iteration would halve the rate (~30fps) and
    // make animations look choppy. The cluster texture scales to the window.
    SDL_Renderer* clusterRen = SDL_CreateRenderer(
        clusterWin, -1, SDL_RENDERER_ACCELERATED);
    // Keep the 1424:280 aspect ratio on resize (letterbox instead of stretch).
    SDL_RenderSetLogicalSize(clusterRen, kClusterW, kClusterH);

    // Mock window (ImGui)
    SDL_Window*   mockWin = SDL_CreateWindow(
        "Mock Controller",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        kMockW, kMockH,
        SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    SDL_Renderer* mockRen = SDL_CreateRenderer(
        mockWin, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);

    // --- ImGui init ---
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    ImGui::StyleColorsDark();
    ImGui_ImplSDL2_InitForSDLRenderer(mockWin, mockRen);
    ImGui_ImplSDLRenderer2_Init(mockRen);

    // --- ImGui controllers ---
    MockController mockCtrl(vv);
    mockCtrl.AddScenario(MakeScenarioNormalDrive());
    mockCtrl.AddScenario(MakeScenarioAPDemo());
    SignalMonitor signalMonitor;

    // --- LVGL init on main thread ---
    // Both renderers (clusterRen, mockRen) were created on this thread.
    // All SDL rendering calls must stay on this thread to satisfy SDL2's
    // thread-safety requirement (D3D11 immediate context is not thread-safe).
    LvglTaskInit(clusterWin, clusterRen, kClusterW, kClusterH);

    // --- Combined render loop on main thread (~60 Hz) ---
    while (running.load(std::memory_order_relaxed)) {
        // Pump the single SDL event queue for both windows.
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            ImGui_ImplSDL2_ProcessEvent(&e);
            if (e.type == SDL_QUIT)
                running.store(false, std::memory_order_relaxed);
            if (e.type == SDL_WINDOWEVENT &&
                e.window.event == SDL_WINDOWEVENT_CLOSE)
                running.store(false, std::memory_order_relaxed);
        }

        // ImGui (Mock Controller + Signal Monitor)
        ImGui_ImplSDLRenderer2_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        ImGui::NewFrame();

        mockCtrl.Draw();
        signalMonitor.Draw();

        ImGui::Render();
        SDL_RenderClear(mockRen);
        ImGui_ImplSDLRenderer2_RenderDrawData(ImGui::GetDrawData(), mockRen);
        SDL_RenderPresent(mockRen);

        // LVGL (Cluster display) — updates state and flushes via sdl_flush
        LvglTaskTick(running);
    }

    // --- Cleanup ---
    running.store(false, std::memory_order_relaxed);
    decodeThread.join();
    canSrcThread.join();

    ImGui_ImplSDLRenderer2_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();

    SDL_DestroyRenderer(mockRen);
    SDL_DestroyWindow(mockWin);
    SDL_DestroyRenderer(clusterRen);
    SDL_DestroyWindow(clusterWin);
    SDL_Quit();

    return 0;
}
