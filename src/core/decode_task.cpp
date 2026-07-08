#include "decode_task.h"
#include "../vehicle/vehicle_state_builder.h"
#include "../vehicle/vehicle_state_service.h"
#include "perf_stats.h"

void DecodePT(const PtFrame& frame, PTSignalCache& cache, uint32_t now_ms);
void DecodeVH(const VhFrame& frame, VHSignalCache& cache, uint32_t now_ms);

#include <chrono>
#include <thread>
#include <cstdio>

namespace {

using Clock = std::chrono::steady_clock;
using us    = std::chrono::microseconds;
using ms    = std::chrono::milliseconds;

uint64_t NowUs()
{
    return static_cast<uint64_t>(
        std::chrono::duration_cast<us>(Clock::now().time_since_epoch()).count());
}

uint32_t NowMs()
{
    return static_cast<uint32_t>(
        std::chrono::duration_cast<ms>(Clock::now().time_since_epoch()).count());
}

} // namespace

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

    static uint32_t dbgTickCount = 0;

    auto doTick = [&]() {
        uint64_t t0 = NowUs();

        SignalCacheSnapshot snap = cache;
        svc.CommitSnapshot(snap);
        svc.MutableStats().snapshot_us = static_cast<uint32_t>(NowUs() - t0);

        uint64_t t1 = NowUs();
        VehicleState built = builder.Build(snap, NowMs());
        svc.MutableStats().builder_us = static_cast<uint32_t>(NowUs() - t1);

        uint64_t t2 = NowUs();
        svc.BackBuffer() = built;
        svc.Swap();
        svc.MutableStats().swap_us  = static_cast<uint32_t>(NowUs() - t2);
        svc.MutableStats().frame_ms = NowMs();
        svc.MutableStats().decode_us = 0;
        lastTickMs = NowMs();

        ++dbgTickCount;
        // Log every ~60 ticks (~1 s) to diagnose the pipeline without flooding
        if (dbgTickCount % 60 == 1) {
            uint32_t now = NowMs();
            fprintf(stderr,
                "[DECODE tick#%u] now=%u"
                " | speed=%.1f ts=%u age=%u speedValid=%d"
                " | gear=%u ts=%u age=%u gearValid=%d"
                " | ptBus=%d vhBus=%d\n",
                dbgTickCount, now,
                snap.pt.UI_gpsVehicleSpeed,
                snap.pt.UI_gpsVehicleSpeed_ts,
                snap.pt.UI_gpsVehicleSpeed_ts ? (now - snap.pt.UI_gpsVehicleSpeed_ts) : 9999u,
                built.speedValid,
                (unsigned)snap.vh.DI_gear,
                snap.vh.DI_gear_ts,
                snap.vh.DI_gear_ts ? (now - snap.vh.DI_gear_ts) : 9999u,
                built.gearValid,
                built.ptBusAlive, built.vhBusAlive);
            fflush(stderr);
        }
    };

    while (running.load(std::memory_order_relaxed)) {
        if (needTick()) {
            doTick();
        }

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

        if (needTick()) {
            doTick();
        }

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

        if (needTick()) {
            doTick();
        }

        std::this_thread::yield();
    }
}
