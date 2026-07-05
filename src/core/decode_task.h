#pragma once
#include "../can/can_queue.h"
#include "../can/can_frame.h"
#include "../can/generated/signal_cache.h"
#include <atomic>
#include <cstdint>

// Shared decode loop (Windows thread + ESP32 FreeRTOS task).
// Platform-specific task creation lives in platform/windows and platform/esp32.

struct DecodeTaskConfig {
    int      maxFramesPerBus = 32;
    uint64_t budgetUs        = 8000;
    uint32_t tickIntervalMs  = 16;
};

void DecodeTaskRun(
    CanQueue<PtFrame, 128>& ptQueue,
    CanQueue<VhFrame, 256>& vhQueue,
    SignalCache&             cache,
    std::atomic<bool>&       running,
    DecodeTaskConfig         cfg = {}
);
