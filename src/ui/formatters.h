#pragma once
#include "../vehicle/vehicle_state.h"

// ---------------------------------------------------------------------------
// Display string helpers for VehicleState enums.
// These are the ONLY place that knows about enum → text mapping.
// UI widgets call these; they must never inspect raw DBC values.
// ---------------------------------------------------------------------------

inline const char* GearStr(Gear g) {
    switch (g) {
        case Gear::Park:    return "P";
        case Gear::Reverse: return "R";
        case Gear::Neutral: return "N";
        case Gear::Drive:   return "D";
        default:            return "?";
    }
}

inline const char* ApStr(ApState s) {
    switch (s) {
        case ApState::Disabled:         return "AP: OFF";
        case ApState::Unavailable:      return "AP: --";
        case ApState::Available:        return "AP: RDY";
        case ApState::ActiveNominal:    return "AP: ON";
        case ApState::ActiveRestricted: return "AP: LTD";
        case ApState::ActiveNavigate:   return "AP: NAV";
        case ApState::Aborting:         return "AP: ABORT";
        case ApState::Aborted:          return "AP: ABRTD";
        case ApState::Fault:            return "AP: FAULT";
        default:                        return "AP: ?";
    }
}

inline const char* LightSwitchStr(LightSwitchMode m) {
    switch (m) {
        case LightSwitchMode::Auto:    return "AUTO";
        case LightSwitchMode::On:      return "ON";
        case LightSwitchMode::Parking: return "POS";
        case LightSwitchMode::Off:     return "OFF";
        default:                       return "?";
    }
}

inline const char* UnitStr(SpeedUnit u) {
    switch (u) {
        case SpeedUnit::Kmh:     return "km/h";
        case SpeedUnit::Mph:     return "mph";
        default:                 return "";
    }
}
