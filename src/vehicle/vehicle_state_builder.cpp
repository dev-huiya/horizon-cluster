#include "vehicle_state_builder.h"
#include "../core/timeout_policy.h"

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

bool VehicleStateBuilder::IsFresh(uint32_t ts, uint32_t now_ms, uint32_t timeout_ms) {
    if (ts == 0) return false;
    return (now_ms - ts) < timeout_ms;
}

Gear VehicleStateBuilder::MapGear(uint8_t raw) {
    // DBC: 0=INVALID, 1=P, 2=R, 3=N, 4=D, 7=SNA
    switch (raw) {
        case 1: return Gear::Park;
        case 2: return Gear::Reverse;
        case 3: return Gear::Neutral;
        case 4: return Gear::Drive;
        default: return Gear::Park;  // caller will set gearValid=false
    }
}

ApState VehicleStateBuilder::MapApState(uint8_t raw) {
    switch (raw) {
        case 0: return ApState::Disabled;
        case 1: return ApState::Unavailable;
        case 2: return ApState::Available;
        case 3: return ApState::ActiveNominal;
        case 4: return ApState::ActiveRestricted;
        case 5: return ApState::ActiveNavigate;
        case 6: return ApState::Aborting;
        case 7: return ApState::Aborted;
        case 8: return ApState::Fault;
        default: return ApState::Disabled;
    }
}

LightSwitchMode VehicleStateBuilder::MapLightSwitch(uint8_t raw) {
    switch (raw) {
        case 0: return LightSwitchMode::Auto;
        case 1: return LightSwitchMode::On;
        case 2: return LightSwitchMode::Parking;
        case 3: return LightSwitchMode::Off;
        default: return LightSwitchMode::Off;
    }
}

SpeedUnit VehicleStateBuilder::MapSpeedUnit(uint8_t raw) {
    switch (raw) {
        case 0: return SpeedUnit::Kmh;
        case 1: return SpeedUnit::Mph;
        default: return SpeedUnit::Unknown;
    }
}

// ---------------------------------------------------------------------------
// Build
// ---------------------------------------------------------------------------

VehicleState VehicleStateBuilder::Build(const SignalCacheSnapshot& s, uint32_t now_ms) const {
    VehicleState out{};

    // --- Bus alive ---
    // PT alive if any PT signal was updated within kBusAliveMs
    out.ptBusAlive = IsFresh(s.pt.DI_gear_ts, now_ms, TimeoutPolicy::kBusAliveMs) ||
                     IsFresh(s.pt.UI_gpsVehicleSpeed_ts, now_ms, TimeoutPolicy::kBusAliveMs);
    out.vhBusAlive = IsFresh(s.vh.UI_lightSwitch_ts, now_ms, TimeoutPolicy::kBusAliveMs) ||
                     IsFresh(s.vh.VCFRONT_turnSignalLeftStatus_ts, now_ms, TimeoutPolicy::kBusAliveMs);

    // --- Speed (passthrough — Builder does NOT convert units) ---
    out.speedValid = IsFresh(s.pt.UI_gpsVehicleSpeed_ts, now_ms, TimeoutPolicy::kDrivingMs);
    if (out.speedValid) {
        out.speed     = s.pt.UI_gpsVehicleSpeed;
        out.speedUnit = MapSpeedUnit(s.pt.UI_speedUnits);
    }

    // --- Gear ---
    {
        uint8_t raw = s.pt.DI_gear;
        bool    fresh = IsFresh(s.pt.DI_gear_ts, now_ms, TimeoutPolicy::kDrivingMs);
        bool    valid_raw = (raw != 0 && raw != 7);  // 0=INVALID, 7=SNA
        out.gearValid = fresh && valid_raw;
        if (out.gearValid) {
            out.gear = MapGear(raw);
        }
    }

    // --- AP ---
    out.apValid = IsFresh(s.pt.DAS_autopilotState_ts, now_ms, TimeoutPolicy::kApMs);
    if (out.apValid) {
        out.apState = MapApState(s.pt.DAS_autopilotState);
    }

    // --- Speed limit ---
    out.speedLimitValid = IsFresh(s.pt.DAS_fusedSpeedLimit_ts, now_ms, TimeoutPolicy::kSpeedLimitMs)
                          && s.pt.DAS_fusedSpeedLimit > 0;
    if (out.speedLimitValid) {
        out.speedLimit = static_cast<int>(s.pt.DAS_fusedSpeedLimit);
    }

    // --- Blinkers (timeout → forced OFF, no hold-last) ---
    out.leftBlink  = IsFresh(s.vh.VCFRONT_turnSignalLeftStatus_ts,  now_ms, TimeoutPolicy::kBlinkerMs)
                     && s.vh.VCFRONT_turnSignalLeftStatus == 1;  // 1=ON
    out.rightBlink = IsFresh(s.vh.VCFRONT_turnSignalRightStatus_ts, now_ms, TimeoutPolicy::kBlinkerMs)
                     && s.vh.VCFRONT_turnSignalRightStatus == 1;

    // --- Lights (hold last on timeout — no Valid flag) ---
    bool lightsFresh = IsFresh(s.vh.UI_lightSwitch_ts, now_ms, TimeoutPolicy::kLightsMs);
    if (lightsFresh) {
        out.lightSwitch = MapLightSwitch(s.vh.UI_lightSwitch);
    }
    bool beamFresh = IsFresh(s.vh.VCFRONT_lowBeamLeftStatus_ts, now_ms, TimeoutPolicy::kLightsMs);
    if (beamFresh) {
        out.lowBeam  = s.vh.VCFRONT_lowBeamLeftStatus  == 1;
        out.highBeam = s.vh.VCFRONT_highBeamLeftStatus == 1;
    }

    return out;
}
