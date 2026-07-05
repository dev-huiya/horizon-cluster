#pragma once
#include <cstdint>

// ---------------------------------------------------------------------------
// Signal stale / timeout thresholds (milliseconds).
//
// Per-field timestamps are stored in SignalCache (codegen).
// VehicleStateBuilder checks these per-category at each Build() call.
//
// Policy per category:
//   Driving / AP / Blinker  → *Valid = false  (UI shows "--" or OFF)
//   Lights / SpeedLimit     → hold last value (no invalid flash)
// ---------------------------------------------------------------------------

namespace TimeoutPolicy {

constexpr uint32_t kDrivingMs    = 500;    // speed, gear
constexpr uint32_t kApMs         = 500;    // apState
constexpr uint32_t kBlinkerMs    = 700;    // leftBlink, rightBlink — forced OFF on expire
constexpr uint32_t kLightsMs     = 1500;   // lightSwitch, lowBeam, highBeam — hold last
constexpr uint32_t kSpeedLimitMs = 3000;   // speedLimit

// Bus-level dead detection (any frame from bus)
constexpr uint32_t kBusAliveMs   = 1000;

} // namespace TimeoutPolicy
