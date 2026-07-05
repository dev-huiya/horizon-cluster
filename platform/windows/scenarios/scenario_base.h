#pragma once
#include "../virtual_vehicle/virtual_vehicle.h"

// ---------------------------------------------------------------------------
// ScenarioBase — interface for coded playback scenarios.
//
// Rules:
//   OnTick() must only call VirtualVehicle API methods.
//   It must NOT touch SignalCache, VehicleState, or LVGL directly.
//   dt is elapsed time in seconds since the previous call.
// ---------------------------------------------------------------------------

class ScenarioBase {
public:
    virtual ~ScenarioBase() = default;
    virtual const char* Name() const = 0;

    // Called by MockController at ~30Hz while scenario is running.
    virtual void OnTick(VirtualVehicle& vv, float dt) = 0;

    // Optional: called when scenario is selected / started / stopped.
    virtual void OnStart(VirtualVehicle& /*vv*/) {}
    virtual void OnStop(VirtualVehicle&  /*vv*/) {}
};
