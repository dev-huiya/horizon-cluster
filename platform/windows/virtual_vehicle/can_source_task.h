#pragma once
#include "virtual_vehicle.h"
#include <atomic>

// ---------------------------------------------------------------------------
// CanSourceTask
//
// Runs on a dedicated std::thread.
// Every 100ms: calls vv.EmitAll() to push CAN frames into the queues,
// simulating the periodic broadcast behaviour of real ECUs.
// Blinker auto-toggle: if blink is enabled, sends ON/OFF at 500ms intervals.
// ---------------------------------------------------------------------------

struct CanSourceConfig {
    uint32_t emitIntervalMs  = 100;   // periodic emit period
    uint32_t blinkIntervalMs = 500;   // blinker toggle period
};

void CanSourceTaskRun(VirtualVehicle&    vv,
                      std::atomic<bool>& running,
                      CanSourceConfig    cfg = {});
