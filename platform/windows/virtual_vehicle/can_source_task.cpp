#include "can_source_task.h"
#include <thread>
#include <chrono>

void CanSourceTaskRun(VirtualVehicle&    vv,
                      std::atomic<bool>& running,
                      CanSourceConfig    cfg)
{
    using Clock = std::chrono::steady_clock;
    using ms    = std::chrono::milliseconds;

    auto lastEmit  = Clock::now();
    auto lastBlink = Clock::now();
    bool blinkPhase = false;

    while (running.load(std::memory_order_relaxed)) {
        auto now = Clock::now();

        // Periodic full emit (~100ms)
        if (std::chrono::duration_cast<ms>(now - lastEmit).count()
                >= static_cast<long long>(cfg.emitIntervalMs)) {
            vv.EmitAll();
            lastEmit = now;
        }

        // Blinker auto-toggle at 500ms
        if (std::chrono::duration_cast<ms>(now - lastBlink).count()
                >= static_cast<long long>(cfg.blinkIntervalMs)) {
            blinkPhase = !blinkPhase;
            vv.EmitVhBlinkers();
            lastBlink = now;
        }

        std::this_thread::sleep_for(ms(10));
    }
}
