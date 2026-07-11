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
    // DBC VAL_ 921 DAS_autopilotState (note the gaps: 6,7,10-13 are unused)
    switch (raw) {
        case 0:  return ApState::Disabled;
        case 1:  return ApState::Unavailable;
        case 2:  return ApState::Available;
        case 3:  return ApState::ActiveNominal;
        case 4:  return ApState::ActiveRestricted;
        case 5:  return ApState::ActiveNavigate;
        case 8:  return ApState::Aborting;
        case 9:  return ApState::Aborted;
        case 14: return ApState::Fault;
        default: return ApState::Disabled;  // 15=SNA and unused → Disabled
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
    // DBC UI_mapSpeedLimitUnits: 0=MPH, 1=KPH
    switch (raw) {
        case 0: return SpeedUnit::Mph;
        case 1: return SpeedUnit::Kmh;
        default: return SpeedUnit::Unknown;
    }
}

BlindSpotWarn VehicleStateBuilder::MapBlindSpot(uint8_t raw) {
    // DBC: 0=NO_WARNING, 1=LEVEL_1, 2=LEVEL_2, 3=SNA
    switch (raw) {
        case 1: return BlindSpotWarn::Level1;
        case 2: return BlindSpotWarn::Level2;
        default: return BlindSpotWarn::None;  // 0 and 3(SNA) → None
    }
}

SideCollisionWarn VehicleStateBuilder::MapSideCollision(uint8_t raw) {
    // DBC: 0=NONE, 1=WARN_LEFT, 2=WARN_RIGHT, 3=WARN_LEFT_RIGHT
    switch (raw) {
        case 1: return SideCollisionWarn::Left;
        case 2: return SideCollisionWarn::Right;
        case 3: return SideCollisionWarn::Both;
        default: return SideCollisionWarn::None;
    }
}

LaneDepartureWarn VehicleStateBuilder::MapLaneDeparture(uint8_t raw) {
    // DBC: 0=NONE,1=LEFT,2=RIGHT,3=LEFT_SEVERE,4=RIGHT_SEVERE,5=SNA
    switch (raw) {
        case 1: return LaneDepartureWarn::Left;
        case 2: return LaneDepartureWarn::Right;
        case 3: return LaneDepartureWarn::LeftSevere;
        case 4: return LaneDepartureWarn::RightSevere;
        default: return LaneDepartureWarn::None;  // 0 and 5(SNA) → None
    }
}

HandsOnWarn VehicleStateBuilder::MapHandsOn(uint8_t raw) {
    // DBC LC_HANDS_ON_* → escalation tiers used by the cluster.
    switch (raw) {
        case 1: case 2: return HandsOnWarn::Requested;  // detected / not-detected
        case 3: return HandsOnWarn::Visual;             // on-screen prompt
        case 4: return HandsOnWarn::Chime1;
        case 5: return HandsOnWarn::Chime2;
        case 6: return HandsOnWarn::Slowing;
        case 7: return HandsOnWarn::StruckOut;
        case 9: case 10: return HandsOnWarn::Escalated;
        default: return HandsOnWarn::None;  // 0=not reqd, 8=suspended, 15=SNA → None
    }
}

// ---------------------------------------------------------------------------
// Build
// ---------------------------------------------------------------------------

VehicleState VehicleStateBuilder::Build(const SignalCacheSnapshot& s, uint32_t now_ms) const {
    VehicleState out{};

    // --- Bus alive ---
    // PT (Chassis) alive if any PT signal was updated within kBusAliveMs
    out.ptBusAlive = IsFresh(s.pt.DAS_autopilotState_ts, now_ms, TimeoutPolicy::kBusAliveMs) ||
                     IsFresh(s.pt.UI_gpsVehicleSpeed_ts, now_ms, TimeoutPolicy::kBusAliveMs);
    // VH (Vehicle) alive — DI_gear now lives on the vehicle bus
    out.vhBusAlive = IsFresh(s.vh.DI_gear_ts, now_ms, TimeoutPolicy::kBusAliveMs) ||
                     IsFresh(s.vh.UI_lightSwitch_ts, now_ms, TimeoutPolicy::kBusAliveMs) ||
                     IsFresh(s.vh.VCFRONT_turnSignalLeftStatus_ts, now_ms, TimeoutPolicy::kBusAliveMs);

    // --- Speed (passthrough — Builder does NOT convert units) ---
    out.speedValid = IsFresh(s.pt.UI_gpsVehicleSpeed_ts, now_ms, TimeoutPolicy::kDrivingMs);
    if (out.speedValid) {
        out.speed     = s.pt.UI_gpsVehicleSpeed;
        out.speedUnit = MapSpeedUnit(s.pt.UI_mapSpeedLimitUnits);
    }

    // --- Gear (0x118 DriveSystemStatus — vehicle bus) ---
    {
        uint8_t raw = s.vh.DI_gear;
        bool    fresh = IsFresh(s.vh.DI_gear_ts, now_ms, TimeoutPolicy::kDrivingMs);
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

    // Hands-on nag (forced None on timeout — stale nag is misleading)
    out.handsOn = IsFresh(s.pt.DAS_autopilotHandsOnState_ts, now_ms, TimeoutPolicy::kApMs)
                      ? MapHandsOn(s.pt.DAS_autopilotHandsOnState)
                      : HandsOnWarn::None;

    // AP set speed (SNA raw 4095 → 409.5). Valid range is 0..<400 km/h.
    out.setSpeedValid = IsFresh(s.pt.DAS_setSpeed_ts, now_ms, TimeoutPolicy::kApMs)
                        && s.pt.DAS_setSpeed >= 0.0f && s.pt.DAS_setSpeed < 400.0f;
    if (out.setSpeedValid) {
        out.setSpeed = s.pt.DAS_setSpeed;
    }
    // ACC speed limit (mph; 0=NONE, 204.6=SNA)
    out.accSpeedLimitValid = IsFresh(s.pt.DAS_accSpeedLimit_ts, now_ms, TimeoutPolicy::kApMs)
                             && s.pt.DAS_accSpeedLimit > 0.0f && s.pt.DAS_accSpeedLimit < 204.0f;
    if (out.accSpeedLimitValid) {
        out.accSpeedLimit = s.pt.DAS_accSpeedLimit;
    }
    out.adaptiveSetSpeed = IsFresh(s.pt.UI_adaptiveSetSpeedEnable_ts, now_ms, TimeoutPolicy::kApMs)
                           && s.pt.UI_adaptiveSetSpeedEnable == 1;

    // --- Speed limit ---
    out.speedLimitValid = IsFresh(s.pt.DAS_fusedSpeedLimit_ts, now_ms, TimeoutPolicy::kSpeedLimitMs)
                          && s.pt.DAS_fusedSpeedLimit > 0;
    if (out.speedLimitValid) {
        out.speedLimit = static_cast<int>(s.pt.DAS_fusedSpeedLimit);
    }

    // --- ADAS warnings (0x399/0x2B9 — forced clear on timeout) ---
    {
        bool wFresh = IsFresh(s.pt.DAS_autopilotState_ts, now_ms, TimeoutPolicy::kWarningMs);
        out.blindSpotLeft  = wFresh ? MapBlindSpot(s.pt.DAS_blindSpotRearLeft)  : BlindSpotWarn::None;
        out.blindSpotRight = wFresh ? MapBlindSpot(s.pt.DAS_blindSpotRearRight) : BlindSpotWarn::None;
        out.sideCollision  = wFresh ? MapSideCollision(s.pt.DAS_sideCollisionWarning) : SideCollisionWarn::None;
        out.forwardCollisionWarn = wFresh && s.pt.DAS_forwardCollisionWarning == 1;
        out.laneDeparture  = wFresh ? MapLaneDeparture(s.pt.DAS_laneDepartureWarning) : LaneDepartureWarn::None;
    }
    out.aebActive = IsFresh(s.pt.DAS_aebEvent_ts, now_ms, TimeoutPolicy::kWarningMs)
                    && s.pt.DAS_aebEvent == 1;

    // --- Brake / stability telltales (0x145 ESP, 0x123 alertMatrix — hold last) ---
    if (IsFresh(s.pt.ESP_ebdFaultLamp_ts, now_ms, TimeoutPolicy::kTelltaleMs)) {
        out.escActive = s.pt.ESP_espLampFlash == 1;
        out.escFault  = s.pt.ESP_espFaultLamp == 1;
        out.absFault  = s.pt.ESP_absFaultLamp == 1;
        out.absActive = s.pt.ESP_absBrakeEvent2 != 0;
        // Red brake = EBD fault OR brake fluid low (fluid bit is on the VH alert matrix)
        out.brakeFault = (s.pt.ESP_ebdFaultLamp == 1) || (s.vh.UI_a031_BrakeFluidLow == 1);
    }

    // --- Park brake (0x118 EPB + 0x123 fault bit) ---
    if (IsFresh(s.vh.DI_epbRequest_ts, now_ms, TimeoutPolicy::kTelltaleMs)) {
        out.parkBrakeOn = s.vh.DI_epbRequest == 1;  // 1=PARK
    }
    if (IsFresh(s.vh.UI_a019_ParkBrakeFault_ts, now_ms, TimeoutPolicy::kTelltaleMs)) {
        out.parkBrakeFault = s.vh.UI_a019_ParkBrakeFault == 1;
    }

    // --- Traction control off / slip start (0x118 mode + 0x123 bit) ---
    if (IsFresh(s.vh.DI_tractionControlMode_ts, now_ms, TimeoutPolicy::kTelltaleMs)) {
        out.tractionControlOff = (s.vh.DI_tractionControlMode != 0) || (s.vh.UI_a018_SlipStartOn == 1);
    }

    // --- TPMS (0x123 — hold last) ---
    if (IsFresh(s.vh.UI_a013_TPMSHardWarning_ts, now_ms, TimeoutPolicy::kTelltaleMs)) {
        out.tpmsHard  = s.vh.UI_a013_TPMSHardWarning == 1 || s.vh.UI_a015_TPMSOverPressureWarning == 1;
        out.tpmsSoft  = s.vh.UI_a014_TPMSSoftWarning == 1 || s.vh.UI_a016_TPMSTemperatureWarning == 1;
        out.tpmsFault = s.vh.UI_a017_TPMSSystemFault == 1;
    }

    // --- Seatbelts (0x3A1 — hold last) ---
    if (IsFresh(s.vh.VCFRONT_driverUnbuckled_ts, now_ms, TimeoutPolicy::kTelltaleMs)) {
        out.driverBeltUnbuckled    = s.vh.VCFRONT_driverUnbuckled == 1;
        out.passengerBeltUnbuckled = s.vh.VCFRONT_passengerUnbuckled == 1;
    }

    // --- Doors (0x123 — hold last) ---
    if (IsFresh(s.vh.UI_a001_DriverDoorOpen_ts, now_ms, TimeoutPolicy::kTelltaleMs)) {
        out.trunkOpen = s.vh.UI_a003_TrunkOpen == 1;
        out.frunkOpen = s.vh.UI_a004_FrunkOpen == 1;
        out.doorOpen  = s.vh.UI_a001_DriverDoorOpen == 1 || s.vh.UI_a002_DoorOpen == 1
                        || out.trunkOpen || out.frunkOpen;
    }

    // --- Powertrain status (hold last) ---
    if (IsFresh(s.vh.UI_trailerMode_ts, now_ms, TimeoutPolicy::kTelltaleMs)) {
        out.trailerMode = s.vh.UI_trailerMode == 1 || s.vh.DI_trailerDetected == 1;
    }
    if (IsFresh(s.vh.DI_vehicleHoldTelltaleOn_ts, now_ms, TimeoutPolicy::kTelltaleMs)) {
        out.vehicleHold = s.vh.DI_vehicleHoldTelltaleOn == 1;
    }
    if (IsFresh(s.vh.DI_regenLight_ts, now_ms, TimeoutPolicy::kTelltaleMs)) {
        out.regenLimited = s.vh.DI_regenLight == 1
                           || s.vh.DI_limitRegenPower == 1 || s.vh.DI_limitRegenTorque == 1;
    }
    // --- Battery / range (UI_Range/idealRange are in miles → convert to km) ---
    constexpr float kMiToKm = 1.609344f;
    out.batterySocValid = IsFresh(s.vh.UI_SOC_ts, now_ms, TimeoutPolicy::kBatteryMs);
    if (out.batterySocValid) {
        out.batterySoc = static_cast<int>(s.vh.UI_SOC);
    }
    out.rangeValid = IsFresh(s.vh.UI_Range_ts, now_ms, TimeoutPolicy::kBatteryMs);
    if (out.rangeValid) {
        out.rangeMi = static_cast<float>(s.vh.UI_Range);
        out.rangeKm = out.rangeMi * kMiToKm;
    }
    if (IsFresh(s.vh.UI_idealRange_ts, now_ms, TimeoutPolicy::kBatteryMs)) {
        out.idealRangeKm = s.vh.UI_idealRange * kMiToKm;
    }
    if (IsFresh(s.vh.UI_odometer_ts, now_ms, TimeoutPolicy::kBatteryMs)) {
        out.odometerKm = s.vh.UI_odometer;
    }

    // Motor power — 11-bit signed raw → sign-extend → x0.5 kW, rear + front.
    auto motorKw = [](uint16_t raw) {
        int v = (raw & 0x400) ? static_cast<int>(raw) - 0x800 : static_cast<int>(raw);
        return v * 0.5f;
    };
    out.motorPowerValid = IsFresh(s.vh.RearPower266_ts, now_ms, TimeoutPolicy::kDrivingMs) ||
                          IsFresh(s.vh.FrontPower2E5_ts, now_ms, TimeoutPolicy::kDrivingMs);
    if (out.motorPowerValid) {
        float kw = 0.0f;
        if (IsFresh(s.vh.RearPower266_ts,  now_ms, TimeoutPolicy::kDrivingMs)) kw += motorKw(s.vh.RearPower266);
        if (IsFresh(s.vh.FrontPower2E5_ts, now_ms, TimeoutPolicy::kDrivingMs)) kw += motorKw(s.vh.FrontPower2E5);
        out.motorPowerKw = kw;
    }

    // Day/night (0=night, 1=day, 3=SNA)
    out.daylightValid = IsFresh(s.pt.UI_isSunUp_ts, now_ms, TimeoutPolicy::kBatteryMs)
                        && s.pt.UI_isSunUp != 3;
    if (out.daylightValid) {
        out.daylight = (s.pt.UI_isSunUp == 1);
    }

    // --- Blinkers (timeout → forced OFF, no hold-last) ---
    out.leftBlink  = IsFresh(s.vh.VCFRONT_turnSignalLeftStatus_ts,  now_ms, TimeoutPolicy::kBlinkerMs)
                     && s.vh.VCFRONT_turnSignalLeftStatus == 1;  // 1=ON
    out.rightBlink = IsFresh(s.vh.VCFRONT_turnSignalRightStatus_ts, now_ms, TimeoutPolicy::kBlinkerMs)
                     && s.vh.VCFRONT_turnSignalRightStatus == 1;
    out.hazard = IsFresh(s.vh.DAS_hazardLightRequest_ts, now_ms, TimeoutPolicy::kBlinkerMs)
                 && s.vh.DAS_hazardLightRequest == 1;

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
    if (IsFresh(s.vh.UI_autoHighBeamEnabled_ts, now_ms, TimeoutPolicy::kLightsMs)) {
        out.autoHighBeam = s.vh.UI_autoHighBeamEnabled == 1;
    }
    if (IsFresh(s.vh.VCFRONT_fogLeftStatus_ts, now_ms, TimeoutPolicy::kLightsMs)) {
        out.frontFogOn = (s.vh.VCFRONT_fogLeftStatus == 1) || (s.vh.VCFRONT_fogRightStatus == 1);
    }
    if (IsFresh(s.vh.VCRIGHT_rearFogLightStatus_ts, now_ms, TimeoutPolicy::kLightsMs)) {
        out.rearFogOn = s.vh.VCRIGHT_rearFogLightStatus == 1;
    }

    return out;
}
