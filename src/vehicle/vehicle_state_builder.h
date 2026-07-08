#pragma once
#include "vehicle_state.h"
#include "../can/generated/signal_cache.h"

// ---------------------------------------------------------------------------
// VehicleStateBuilder
//
// Transforms a SignalCacheSnapshot into a VehicleState.
// - Reads ONLY from snapshot (never from live SignalCache).
// - Applies per-category stale timeouts (timeout_policy.h).
// - All DBC raw→enum conversions happen here.
// - No LVGL, no CAN, no queues.
// ---------------------------------------------------------------------------

class VehicleStateBuilder {
public:
    // Build a complete VehicleState from the snapshot taken at now_ms.
    VehicleState Build(const SignalCacheSnapshot& snap, uint32_t now_ms) const;

private:
    // Timeout helpers
    static bool IsFresh(uint32_t ts, uint32_t now_ms, uint32_t timeout_ms);

    // DBC raw → enum conversions
    static Gear              MapGear(uint8_t raw);
    static ApState           MapApState(uint8_t raw);
    static LightSwitchMode   MapLightSwitch(uint8_t raw);
    static SpeedUnit         MapSpeedUnit(uint8_t raw);
    static BlindSpotWarn     MapBlindSpot(uint8_t raw);
    static SideCollisionWarn MapSideCollision(uint8_t raw);
    static LaneDepartureWarn MapLaneDeparture(uint8_t raw);
    static HandsOnWarn       MapHandsOn(uint8_t raw);
};
