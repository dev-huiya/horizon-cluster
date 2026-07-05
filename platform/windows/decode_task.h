#pragma once
#include "../../src/can/can_queue.h"
#include "../../src/can/can_frame.h"
#include "../../src/can/generated/signal_cache.h"
#include <atomic>

// ---------------------------------------------------------------------------
// DecodeTask — runs on a dedicated std::thread (Windows).
//              Maps to DecodeTask / Core0 on ESP32 (V2).
//
// Loop contract:
//   1. Tick-first: if 16ms has elapsed, Snapshot → Build → Swap immediately.
//   2. Drain PT queue (budget: 32 frames OR 8ms).
//   3. Tick check again before draining VH.
//   4. Drain VH queue (same budget).
//   5. yield and repeat.
// ---------------------------------------------------------------------------

struct DecodeTaskConfig {
    int      maxFramesPerBus = 32;
    uint64_t budgetUs        = 8000;   // 8ms per drain pass
    uint32_t tickIntervalMs  = 16;     // ~60Hz
};

void DecodeTaskRun(
    CanQueue<PtFrame, 128>& ptQueue,
    CanQueue<VhFrame, 256>& vhQueue,
    SignalCache&             cache,
    std::atomic<bool>&       running,
    DecodeTaskConfig         cfg = {}
);
