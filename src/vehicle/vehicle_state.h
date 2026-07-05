#pragma once
#include <cstdint>

// ---------------------------------------------------------------------------
// Enums — DBC values are preserved as much as possible.
// Conversion from raw DBC integers to these enums happens in
// VehicleStateBuilder, not here and never in the UI.
// ---------------------------------------------------------------------------

enum class Gear : uint8_t {
    Park    = 0,
    Reverse = 1,
    Neutral = 2,
    Drive   = 3,
};

// DAS_autopilotState — full set from DBC (do not collapse to simpler enum)
enum class ApState : uint8_t {
    Disabled          = 0,
    Unavailable       = 1,
    Available         = 2,
    ActiveNominal     = 3,
    ActiveRestricted  = 4,
    ActiveNavigate    = 5,
    Aborting          = 6,
    Aborted           = 7,
    Fault             = 8,
};

// UI_lightSwitch
enum class LightSwitchMode : uint8_t {
    Auto    = 0,
    On      = 1,
    Parking = 2,
    Off     = 3,
};

// Speed unit passthrough from DBC unit signal
enum class SpeedUnit : uint8_t {
    Unknown = 0,
    Kmh     = 1,
    Mph     = 2,
};

// ---------------------------------------------------------------------------
// VehicleState — the only data type the UI layer is allowed to read.
//
// Rules:
//   - Every field that can be stale has a paired *Valid bool.
//   - Fields without Valid use Hold-Last on timeout (lights, doors in V2).
//   - Blinkers: no Valid flag — timeout forces false (OFF).
//   - UI must show "--" when *Valid is false. Never show 0 as a fallback.
// ---------------------------------------------------------------------------

struct VehicleState {
    // Bus health (ImGui debug only — Cluster UI does not render these in V1)
    bool ptBusAlive = false;
    bool vhBusAlive = false;

    // --- Driving ---
    float     speed     = 0.0f;         // DBC passthrough (UI_gpsVehicleSpeed)
    SpeedUnit speedUnit = SpeedUnit::Unknown;
    bool      speedValid = false;

    Gear gear      = Gear::Park;
    bool gearValid = false;

    // --- Autopilot ---
    ApState apState = ApState::Disabled;
    bool    apValid = false;

    // --- Lights ---
    LightSwitchMode lightSwitch = LightSwitchMode::Off;
    bool lowBeam  = false;
    bool highBeam = false;

    // --- Turn signals ---
    // Timeout → forced OFF (no Valid flag — frozen ON is worse than false OFF)
    bool leftBlink  = false;
    bool rightBlink = false;

    // --- Speed limit ---
    int  speedLimit      = 0;
    bool speedLimitValid = false;
};
