#include "vehicle/vehicle_state_builder.h"
#include "can/generated/signal_cache.h"
#include "core/timeout_policy.h"

#include <cassert>
#include <cstdio>

int main()
{
    VehicleStateBuilder builder;
    SignalCacheSnapshot snap{};
    const uint32_t now_ms = 10'000;

    snap.pt.UI_gpsVehicleSpeed       = 65.0f;
    snap.pt.UI_gpsVehicleSpeed_ts    = now_ms;
    snap.pt.UI_speedUnits            = 0;
    snap.pt.UI_speedUnits_ts         = now_ms;
    snap.pt.DI_gear                  = 4;
    snap.pt.DI_gear_ts               = now_ms;
    snap.pt.DAS_autopilotState       = 3;
    snap.pt.DAS_autopilotState_ts    = now_ms;

    VehicleState fresh = builder.Build(snap, now_ms);
    assert(fresh.speedValid);
    assert(fresh.speed == 65.0f);
    assert(fresh.speedUnit == SpeedUnit::Kmh);
    assert(fresh.gearValid);
    assert(fresh.gear == Gear::Drive);
    assert(fresh.apValid);
    assert(fresh.apState == ApState::ActiveNominal);

    const uint32_t stale_ms = now_ms + TimeoutPolicy::kDrivingMs + 1;
    VehicleState stale = builder.Build(snap, stale_ms);
    assert(!stale.speedValid);
    assert(!stale.gearValid);

    std::printf("vehicle_state_builder: all checks passed\n");
    return 0;
}
