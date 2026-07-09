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
    snap.pt.UI_mapSpeedLimitUnits    = 1;   // 0=MPH, 1=KPH
    snap.pt.UI_mapSpeedLimitUnits_ts = now_ms;
    snap.vh.DI_gear                  = 4;   // 0x118 is on the vehicle bus
    snap.vh.DI_gear_ts               = now_ms;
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

    // Motor power: 11-bit signed sign-extension. -50 kW = signed -100 (0.5 kW/unit)
    // = 0x79C as an 11-bit two's-complement raw.
    snap.vh.RearPower266     = 0x79C;
    snap.vh.RearPower266_ts  = now_ms;
    snap.vh.FrontPower2E5    = 0;
    snap.vh.FrontPower2E5_ts = now_ms;
    VehicleState mp = builder.Build(snap, now_ms);
    assert(mp.motorPowerValid);
    assert(mp.motorPowerKw == -50.0f);   // negative → sign-extended correctly

    const uint32_t stale_ms = now_ms + TimeoutPolicy::kDrivingMs + 1;
    VehicleState stale = builder.Build(snap, stale_ms);
    assert(!stale.speedValid);
    assert(!stale.gearValid);

    std::printf("vehicle_state_builder: all checks passed\n");
    return 0;
}
