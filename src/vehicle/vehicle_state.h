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

// DAS_autopilotState — enum values match the DBC raw codes exactly
// (VAL_ 921 DAS_autopilotState). Do not renumber.
enum class ApState : uint8_t {
    Disabled          = 0,
    Unavailable       = 1,
    Available         = 2,
    ActiveNominal     = 3,
    ActiveRestricted  = 4,
    ActiveNavigate    = 5,
    Aborting          = 8,
    Aborted           = 9,
    Fault             = 14,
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

// DAS_blindSpotRearLeft/Right — severity climbs; DAS already factors in the
// turn signal, so LEVEL_2 arrives directly on the bus (no combining here).
enum class BlindSpotWarn : uint8_t {
    None   = 0,
    Level1 = 1,
    Level2 = 2,
};

// DAS_sideCollisionWarning
enum class SideCollisionWarn : uint8_t {
    None  = 0,
    Left  = 1,
    Right = 2,
    Both  = 3,
};

// DAS_laneDepartureWarning
enum class LaneDepartureWarn : uint8_t {
    None       = 0,
    Left       = 1,
    Right      = 2,
    LeftSevere = 3,
    RightSevere= 4,
};

// DAS_autopilotHandsOnState — "hold the steering wheel" nag escalation.
enum class HandsOnWarn : uint8_t {
    None      = 0,  // not required / detected
    Requested = 1,  // hands requested, detected on wheel
    Visual    = 2,  // on-screen prompt
    Chime1    = 3,
    Chime2    = 4,
    Escalated = 5,  // escalated chimes
    Slowing   = 6,  // vehicle slowing
    StruckOut = 7,  // AP disabled for the drive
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

    HandsOnWarn handsOn = HandsOnWarn::None;  // hands-on nag (forced None on timeout)

    float setSpeed      = 0.0f;   // DAS_setSpeed (km/h) — AP/TACC target
    bool  setSpeedValid = false;
    float accSpeedLimit = 0.0f;   // DAS_accSpeedLimit (mph) — ACC ceiling
    bool  accSpeedLimitValid = false;
    bool  adaptiveSetSpeed = false;

    // --- ADAS warnings (timeout → forced clear; stale safety warning is worse) ---
    BlindSpotWarn     blindSpotLeft   = BlindSpotWarn::None;
    BlindSpotWarn     blindSpotRight  = BlindSpotWarn::None;
    SideCollisionWarn sideCollision   = SideCollisionWarn::None;
    bool              forwardCollisionWarn = false;
    LaneDepartureWarn laneDeparture   = LaneDepartureWarn::None;
    bool              aebActive       = false;

    // --- Brake / stability telltales (hold-last) ---
    bool brakeFault         = false;  // red: EBD fault OR brake fluid low
    bool absFault           = false;  // amber ABS fault
    bool absActive          = false;  // green flashing: ABS actively braking
    bool escActive          = false;  // ESC flashing = active control
    bool escFault           = false;  // ESC solid = fault
    bool parkBrakeOn        = false;  // red: park brake engaged
    bool parkBrakeFault     = false;  // amber: park brake electrical fault
    bool tractionControlOff = false;  // traction off / slip start

    // --- TPMS ---
    bool tpmsSoft  = false;
    bool tpmsHard  = false;
    bool tpmsFault = false;  // TPMS system fault (blinking)

    // --- Occupant / body ---
    bool driverBeltUnbuckled    = false;
    bool passengerBeltUnbuckled = false;
    bool doorOpen  = false;  // any door open
    bool trunkOpen = false;
    bool frunkOpen = false;

    // --- Powertrain status telltales ---
    bool trailerMode  = false;
    bool vehicleHold  = false;
    bool regenLimited = false;

    // --- Battery / range (right panel) ---
    int   batterySoc      = 0;      // % (UI_SOC)
    bool  batterySocValid = false;
    float rangeKm         = 0.0f;   // UI_Range (mi) → km
    float rangeMi         = 0.0f;   // UI_Range raw (mi) — used when unit is mph
    bool  rangeValid      = false;
    float idealRangeKm    = 0.0f;   // UI_idealRange (mi) → km
    float odometerKm      = 0.0f;   // UI_odometer

    // --- Day/night (UI_isSunUp) — drives white/dark theme ---
    bool daylight      = false;     // true=day (white theme), false=night (dark)
    bool daylightValid = false;

    // --- Motor power (kW, signed: +drive / -regen) ---
    float motorPowerKw      = 0.0f;   // RearPower266 + FrontPower2E5
    bool  motorPowerValid   = false;

    // --- Lights ---
    LightSwitchMode lightSwitch = LightSwitchMode::Off;
    bool lowBeam      = false;
    bool highBeam     = false;
    bool autoHighBeam = false;  // auto high beam enabled
    bool frontFogOn   = false;  // front fog lamp(s) on
    bool rearFogOn    = false;  // rear fog lamp on

    // --- Turn signals ---
    // Timeout → forced OFF (no Valid flag — frozen ON is worse than false OFF)
    bool leftBlink  = false;
    bool rightBlink = false;
    bool hazard     = false;   // both blinkers (DAS_hazardLightRequest)

    // --- Speed limit ---
    int  speedLimit      = 0;
    bool speedLimitValid = false;
};
