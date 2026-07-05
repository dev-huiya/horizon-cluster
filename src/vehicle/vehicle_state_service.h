#pragma once
#include "vehicle_state.h"
#include "../can/generated/signal_cache.h"
#include "../core/perf_stats.h"
#include <atomic>

// ---------------------------------------------------------------------------
// VehicleStateService — singleton, double-buffered state store.
//
// Write path (DecodeTask only):
//   BackBuffer()  — write new VehicleState here
//   Swap()        — atomically flip front/back
//   CommitSnapshot() — store the last Snapshot used by the Builder
//
// Read path (LvglTask / any):
//   GetState()    — returns const ref to front buffer (lock-free)
//   LastSnapshot() — returns the Snapshot used in the last Build()
//   Stats()        — perf counters, written by Decode/LvglTask
//
// Thread safety:
//   Swap() uses std::atomic. GetState() is lock-free.
//   Stats() is written by two threads (Decode + LVGL); small races are
//   acceptable for display-only perf counters.
// ---------------------------------------------------------------------------

class VehicleStateService {
public:
    static VehicleStateService& Instance();

    // --- Read (LvglTask / UI) ---
    const VehicleState&       GetState()      const;
    const SignalCacheSnapshot& LastSnapshot()  const;
    const PerfStats&           Stats()         const;

    // --- Write (DecodeTask only) ---
    VehicleState&  BackBuffer();
    void           Swap();
    void           CommitSnapshot(const SignalCacheSnapshot& snap);
    PerfStats&     MutableStats();

private:
    VehicleStateService() = default;

    VehicleState        buffers_[2]  = {};
    std::atomic<int>    front_       = {0};
    SignalCacheSnapshot lastSnap_    = {};
    PerfStats           stats_       = {};
};
