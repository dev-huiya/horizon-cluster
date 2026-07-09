#include "virtual_vehicle.h"

VirtualVehicle::VirtualVehicle(CanQueue<PtFrame, 128>& ptQ,
                                CanQueue<VhFrame, 256>& vhQ)
    : ptQ_(ptQ), vhQ_(vhQ)
{
    // Sensible defaults
    vhCache_.DI_gear               = 1;   // Park (0x118 is on the vehicle bus)
    ptCache_.DAS_autopilotState    = 1;   // Unavailable
    vhCache_.UI_lightSwitch        = 0;   // Auto
    ptCache_.UI_mapSpeedLimitUnits = 1;   // KPH (default km)
}

// ---------------------------------------------------------------------------
// Setters
// ---------------------------------------------------------------------------

void VirtualVehicle::SetSpeed(float kmh) {
    std::lock_guard<std::mutex> lk(mutex_);
    ptCache_.UI_gpsVehicleSpeed = kmh;
}

void VirtualVehicle::SetSpeedUnit(SpeedUnit unit) {
    std::lock_guard<std::mutex> lk(mutex_);
    // DBC UI_mapSpeedLimitUnits: 0=MPH, 1=KPH
    ptCache_.UI_mapSpeedLimitUnits = (unit == SpeedUnit::Kmh) ? 1u : 0u;
}

void VirtualVehicle::SetGear(Gear g) {
    std::lock_guard<std::mutex> lk(mutex_);
    // Reverse the Gear enum back to DBC raw (0x118 lives on the vehicle bus)
    switch (g) {
        case Gear::Park:    vhCache_.DI_gear = 1; break;
        case Gear::Reverse: vhCache_.DI_gear = 2; break;
        case Gear::Neutral: vhCache_.DI_gear = 3; break;
        case Gear::Drive:   vhCache_.DI_gear = 4; break;
    }
}

void VirtualVehicle::SetApState(ApState s) {
    std::lock_guard<std::mutex> lk(mutex_);
    ptCache_.DAS_autopilotState = static_cast<uint8_t>(s);
}

void VirtualVehicle::SetSpeedLimit(int kmh) {
    std::lock_guard<std::mutex> lk(mutex_);
    ptCache_.DAS_fusedSpeedLimit = static_cast<uint8_t>(kmh);
}

void VirtualVehicle::SetLeftBlink(bool on) {
    std::lock_guard<std::mutex> lk(mutex_);
    vhCache_.VCFRONT_turnSignalLeftStatus = on ? 1u : 0u;
}

void VirtualVehicle::SetRightBlink(bool on) {
    std::lock_guard<std::mutex> lk(mutex_);
    vhCache_.VCFRONT_turnSignalRightStatus = on ? 1u : 0u;
}

void VirtualVehicle::SetHazard(bool on) {
    std::lock_guard<std::mutex> lk(mutex_);
    vhCache_.DAS_hazardLightRequest = on ? 1u : 0u;
}

void VirtualVehicle::SetDaylight(bool day) {
    std::lock_guard<std::mutex> lk(mutex_);
    ptCache_.UI_isSunUp = day ? 1u : 0u;   // 1=day, 0=night
}

void VirtualVehicle::SetBlindSpot(bool left, int level) {
    std::lock_guard<std::mutex> lk(mutex_);
    uint8_t v = (uint8_t)level;   // 0=none,1=L1,2=L2 (0x399)
    if (left) ptCache_.DAS_blindSpotRearLeft = v;
    else      ptCache_.DAS_blindSpotRearRight = v;
}

void VirtualVehicle::SetMotorPower(float kw) {
    std::lock_guard<std::mutex> lk(mutex_);
    // Put it all on the rear motor. Encode as 11-bit signed at 0.5 kW/unit.
    int sv = (int)(kw * 2.0f);
    if (sv < 0) sv += 0x800;
    vhCache_.RearPower266  = (uint16_t)(sv & 0x7FF);
    vhCache_.FrontPower2E5 = 0;
}

void VirtualVehicle::SetLightSwitch(LightSwitchMode m) {
    std::lock_guard<std::mutex> lk(mutex_);
    vhCache_.UI_lightSwitch = static_cast<uint8_t>(m);
}

void VirtualVehicle::SetLowBeam(bool on) {
    std::lock_guard<std::mutex> lk(mutex_);
    vhCache_.VCFRONT_lowBeamLeftStatus = on ? 1u : 0u;
}

void VirtualVehicle::SetHighBeam(bool on) {
    std::lock_guard<std::mutex> lk(mutex_);
    vhCache_.VCFRONT_highBeamLeftStatus = on ? 1u : 0u;
}

// ---------------------------------------------------------------------------
// Emit helpers (snapshot local copy, then encode + push)
// ---------------------------------------------------------------------------

void VirtualVehicle::EmitVhBlinkers() {
    VHSignalCache snap; { std::lock_guard<std::mutex> lk(mutex_); snap = vhCache_; }
    vhQ_.pushDropOldest(EncodeVH_0x3F5(snap));
}

void VirtualVehicle::EmitAll() {
    PTSignalCache pt; VHSignalCache vh;
    { std::lock_guard<std::mutex> lk(mutex_); pt = ptCache_; vh = vhCache_; }

    // PT (Chassis) bus
    ptQ_.pushDropOldest(EncodePT_0x3D9(pt));
    ptQ_.pushDropOldest(EncodePT_0x399(pt));
    ptQ_.pushDropOldest(EncodePT_0x2B9(pt));
    ptQ_.pushDropOldest(EncodePT_0x389(pt));
    ptQ_.pushDropOldest(EncodePT_0x3F8(pt));
    ptQ_.pushDropOldest(EncodePT_0x145(pt));
    ptQ_.pushDropOldest(EncodePT_0x2D3(pt));

    // VH (Vehicle) bus
    vhQ_.pushDropOldest(EncodeVH_0x118(vh));
    vhQ_.pushDropOldest(EncodeVH_0x123(vh));
    vhQ_.pushDropOldest(EncodeVH_0x3F5(vh));
    vhQ_.pushDropOldest(EncodeVH_0x3B3(vh));
    vhQ_.pushDropOldest(EncodeVH_0x3A1(vh));
    vhQ_.pushDropOldest(EncodeVH_0x273(vh));
    vhQ_.pushDropOldest(EncodeVH_0x293(vh));
    vhQ_.pushDropOldest(EncodeVH_0x2B6(vh));
    vhQ_.pushDropOldest(EncodeVH_0x267(vh));
    vhQ_.pushDropOldest(EncodeVH_0x1D6(vh));
    vhQ_.pushDropOldest(EncodeVH_0x334(vh));
    vhQ_.pushDropOldest(EncodeVH_0x3E9(vh));
    vhQ_.pushDropOldest(EncodeVH_0x33A(vh));
    vhQ_.pushDropOldest(EncodeVH_0x3F3(vh));
    vhQ_.pushDropOldest(EncodeVH_0x3E3(vh));
    vhQ_.pushDropOldest(EncodeVH_0x266(vh));
    vhQ_.pushDropOldest(EncodeVH_0x2E5(vh));
}

// ---------------------------------------------------------------------------
// Telltale / warning / battery setters (write underlying raw signals)
// ---------------------------------------------------------------------------

void VirtualVehicle::SetAutoHighBeam(bool on) {
    std::lock_guard<std::mutex> lk(mutex_); vhCache_.UI_autoHighBeamEnabled = on ? 1u : 0u;
}
void VirtualVehicle::SetFrontFog(bool on) {
    std::lock_guard<std::mutex> lk(mutex_);
    vhCache_.VCFRONT_fogLeftStatus  = on ? 1u : 0u;
    vhCache_.VCFRONT_fogRightStatus = on ? 1u : 0u;
}
void VirtualVehicle::SetRearFog(bool on) {
    std::lock_guard<std::mutex> lk(mutex_); vhCache_.VCRIGHT_rearFogLightStatus = on ? 1u : 0u;
}
void VirtualVehicle::SetBrakeFault(bool on) {
    std::lock_guard<std::mutex> lk(mutex_); ptCache_.ESP_ebdFaultLamp = on ? 1u : 0u;
}
void VirtualVehicle::SetAbsFault(bool on) {
    std::lock_guard<std::mutex> lk(mutex_); ptCache_.ESP_absFaultLamp = on ? 1u : 0u;
}
void VirtualVehicle::SetAbsActive(bool on) {
    std::lock_guard<std::mutex> lk(mutex_); ptCache_.ESP_absBrakeEvent2 = on ? 1u : 0u;
}
void VirtualVehicle::SetEscActive(bool on) {
    std::lock_guard<std::mutex> lk(mutex_); ptCache_.ESP_espLampFlash = on ? 1u : 0u;
}
void VirtualVehicle::SetEscFault(bool on) {
    std::lock_guard<std::mutex> lk(mutex_); ptCache_.ESP_espFaultLamp = on ? 1u : 0u;
}
void VirtualVehicle::SetParkBrakeOn(bool on) {
    std::lock_guard<std::mutex> lk(mutex_); vhCache_.DI_epbRequest = on ? 1u : 0u;
}
void VirtualVehicle::SetParkBrakeFault(bool on) {
    std::lock_guard<std::mutex> lk(mutex_); vhCache_.UI_a019_ParkBrakeFault = on ? 1u : 0u;
}
void VirtualVehicle::SetTractionOff(bool on) {
    std::lock_guard<std::mutex> lk(mutex_); vhCache_.DI_tractionControlMode = on ? 1u : 0u;
}
void VirtualVehicle::SetTpms(int level) {
    std::lock_guard<std::mutex> lk(mutex_);
    vhCache_.UI_a014_TPMSSoftWarning = (level == 1) ? 1u : 0u;
    vhCache_.UI_a013_TPMSHardWarning = (level == 2) ? 1u : 0u;
    vhCache_.UI_a017_TPMSSystemFault = (level == 3) ? 1u : 0u;
}
void VirtualVehicle::SetSeatbelt(bool on) {
    std::lock_guard<std::mutex> lk(mutex_); vhCache_.VCFRONT_driverUnbuckled = on ? 1u : 0u;
}
void VirtualVehicle::SetDoorOpen(bool on) {
    std::lock_guard<std::mutex> lk(mutex_); vhCache_.UI_a001_DriverDoorOpen = on ? 1u : 0u;
}
void VirtualVehicle::SetFcw(bool on) {
    std::lock_guard<std::mutex> lk(mutex_); ptCache_.DAS_forwardCollisionWarning = on ? 1u : 0u;
}
void VirtualVehicle::SetLdw(bool on) {
    std::lock_guard<std::mutex> lk(mutex_); ptCache_.DAS_laneDepartureWarning = on ? 1u : 0u;
}
void VirtualVehicle::SetRegenLimited(bool on) {
    std::lock_guard<std::mutex> lk(mutex_); vhCache_.DI_regenLight = on ? 1u : 0u;
}
void VirtualVehicle::SetVehicleHold(bool on) {
    std::lock_guard<std::mutex> lk(mutex_); vhCache_.DI_vehicleHoldTelltaleOn = on ? 1u : 0u;
}
void VirtualVehicle::SetApHandsOn(int level) {
    std::lock_guard<std::mutex> lk(mutex_); ptCache_.DAS_autopilotHandsOnState = (uint8_t)level;
}
void VirtualVehicle::SetApSetSpeed(float kmh) {
    std::lock_guard<std::mutex> lk(mutex_); ptCache_.DAS_setSpeed = kmh;
}
void VirtualVehicle::SetBatterySoc(int pct) {
    std::lock_guard<std::mutex> lk(mutex_); vhCache_.UI_SOC = (uint8_t)pct;
}
void VirtualVehicle::SetRangeKm(int km) {
    std::lock_guard<std::mutex> lk(mutex_);
    vhCache_.UI_Range = (uint16_t)(km / 1.609344f);  // signal is in miles
}
