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
constexpr uint32_t kApMs         = 500;    // apState, setSpeed, handsOn
constexpr uint32_t kBlinkerMs    = 700;    // leftBlink, rightBlink — forced OFF on expire
constexpr uint32_t kLightsMs     = 1500;   // lightSwitch, lowBeam, highBeam — hold last
constexpr uint32_t kSpeedLimitMs = 3000;   // speedLimit
constexpr uint32_t kWarningMs    = 700;    // ADAS warnings (blindspot, FCW, LDW, AEB) — forced clear
constexpr uint32_t kTelltaleMs   = 1500;   // brake/ABS/ESC/TPMS/belt/door/etc — hold last
constexpr uint32_t kBatteryMs    = 3000;   // SOC / range — slow, invalidate to "--" if stale

// Bus-level dead detection (any frame from bus)
constexpr uint32_t kBusAliveMs   = 1000;

} // namespace TimeoutPolicy
