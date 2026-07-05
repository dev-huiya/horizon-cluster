#include "decode_task.h"
#include "../../src/vehicle/vehicle_state_builder.h"
#include "../../src/vehicle/vehicle_state_service.h"
#include "../../src/core/perf_stats.h"

// Codegen prototypes
void DecodePT(const PtFrame& frame, PTSignalCache& cache, uint32_t now_ms);
void DecodeVH(const VhFrame& frame, VHSignalCache& cache, uint32_t now_ms);

#include <chrono>
#include <thread>

using Clock = std::chrono::steady_clock;
using us    = std::chrono::microseconds;
using ms    = std::chrono::milliseconds;

static uint64_t NowUs() {
    return static_cast<uint64_t>(
        std::chrono::duration_cast<us>(Clock::now().time_since_epoch()).count());
}

static uint32_t NowMs() {
    return static_cast<uint32_t>(
        std::chrono::duration_cast<ms>(Clock::now().time_since_epoch()).count());
}

// ---------------------------------------------------------------------------

void DecodeTaskRun(
    CanQueue<PtFrame, 128>& ptQ,
    CanQueue<VhFrame, 256>& vhQ,
    SignalCache&             cache,
    std::atomic<bool>&       running,
    DecodeTaskConfig         cfg)
{
    VehicleStateBuilder builder;
    auto& svc = VehicleStateService::Instance();

    uint32_t lastTickMs = 0;

    auto needTick = [&]() -> bool {
        return (NowMs() - lastTickMs) >= cfg.tickIntervalMs;
    };

    auto doTick = [&]() {
        uint64_t t0 = NowUs();

        // Snapshot — memcpy of SignalCache (lockless: only this thread writes cache)
        SignalCacheSnapshot snap = cache;
        svc.CommitSnapshot(snap);
        svc.MutableStats().snapshot_us = static_cast<uint32_t>(NowUs() - t0);

        // Build
        uint64_t t1 = NowUs();
        svc.BackBuffer() = builder.Build(snap, NowMs());
        svc.MutableStats().builder_us = static_cast<uint32_t>(NowUs() - t1);

        // Swap
        uint64_t t2 = NowUs();
        svc.Swap();
        svc.MutableStats().swap_us    = static_cast<uint32_t>(NowUs() - t2);
        svc.MutableStats().frame_ms   = NowMs();

        // Reset decode accumulator for next frame
        svc.MutableStats().decode_us = 0;
        lastTickMs = NowMs();
    };

    while (running.load(std::memory_order_relaxed)) {

        // 1. Tick-first
        if (needTick()) {
            doTick();
        }

        // 2. Drain PT
        {
            int      budget   = cfg.maxFramesPerBus;
            uint64_t deadline = NowUs() + cfg.budgetUs;
            PtFrame  frame;

            while (budget-- > 0 && NowUs() < deadline && ptQ.pop(frame)) {
                uint64_t t = NowUs();
                DecodePT(frame, cache.pt, NowMs());
                svc.MutableStats().decode_us += static_cast<uint32_t>(NowUs() - t);
            }
        }

        // 3. Tick check after PT drain
        if (needTick()) {
            doTick();
        }

        // 4. Drain VH
        {
            int      budget   = cfg.maxFramesPerBus;
            uint64_t deadline = NowUs() + cfg.budgetUs;
            VhFrame  frame;

            while (budget-- > 0 && NowUs() < deadline && vhQ.pop(frame)) {
                uint64_t t = NowUs();
                DecodeVH(frame, cache.vh, NowMs());
                svc.MutableStats().decode_us += static_cast<uint32_t>(NowUs() - t);
            }
        }

        // 5. Final tick check + yield
        if (needTick()) {
            doTick();
        }

        std::this_thread::yield();
    }
}
