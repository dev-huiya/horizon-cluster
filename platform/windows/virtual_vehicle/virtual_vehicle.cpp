#include "virtual_vehicle.h"

VirtualVehicle::VirtualVehicle(CanQueue<PtFrame, 128>& ptQ,
                                CanQueue<VhFrame, 256>& vhQ)
    : ptQ_(ptQ), vhQ_(vhQ)
{
    // Sensible defaults
    ptCache_.DI_gear             = 1;   // Park
    ptCache_.DAS_autopilotState  = 1;   // Unavailable
    vhCache_.UI_lightSwitch      = 0;   // Auto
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
    ptCache_.UI_speedUnits = (unit == SpeedUnit::Mph) ? 1u : 0u;
}

void VirtualVehicle::SetGear(Gear g) {
    std::lock_guard<std::mutex> lk(mutex_);
    // Reverse the Gear enum back to DBC raw
    switch (g) {
        case Gear::Park:    ptCache_.DI_gear = 1; break;
        case Gear::Reverse: ptCache_.DI_gear = 2; break;
        case Gear::Neutral: ptCache_.DI_gear = 3; break;
        case Gear::Drive:   ptCache_.DI_gear = 4; break;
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

void VirtualVehicle::EmitPtSpeed() {
    PTSignalCache snap; { std::lock_guard<std::mutex> lk(mutex_); snap = ptCache_; }
    ptQ_.pushDropOldest(EncodePT_0x3D9(snap));
}

void VirtualVehicle::EmitPtGear() {
    PTSignalCache snap; { std::lock_guard<std::mutex> lk(mutex_); snap = ptCache_; }
    ptQ_.pushDropOldest(EncodePT_0x118(snap));
}

void VirtualVehicle::EmitPtAp() {
    PTSignalCache snap; { std::lock_guard<std::mutex> lk(mutex_); snap = ptCache_; }
    ptQ_.pushDropOldest(EncodePT_0x399(snap));
}

void VirtualVehicle::EmitVhBlinkers() {
    VHSignalCache snap; { std::lock_guard<std::mutex> lk(mutex_); snap = vhCache_; }
    vhQ_.pushDropOldest(EncodeVH_0x3F5(snap));
}

void VirtualVehicle::EmitVhLights() {
    VHSignalCache snap; { std::lock_guard<std::mutex> lk(mutex_); snap = vhCache_; }
    vhQ_.pushDropOldest(EncodeVH_0x3E9(snap));
}

void VirtualVehicle::EmitAll() {
    EmitPtSpeed();
    EmitPtGear();
    EmitPtAp();
    EmitVhBlinkers();
    EmitVhLights();
}
