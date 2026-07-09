#include "mock_controller.h"
#include "../scenarios/scenario_base.h"
#include "../../../src/vehicle/vehicle_state_service.h"
#include "imgui.h"
#include <cstdio>

static const char* kGearNames[]  = { "P", "R", "N", "D" };
static const Gear  kGears[]      = { Gear::Park, Gear::Reverse, Gear::Neutral, Gear::Drive };

static const char* kApNames[] = {
    "Disabled", "Unavailable", "Available",
    "ActiveNominal", "ActiveRestricted", "ActiveNavigate",
    "Aborting", "Aborted", "Fault"
};
static const ApState kApStates[] = {
    ApState::Disabled, ApState::Unavailable, ApState::Available,
    ApState::ActiveNominal, ApState::ActiveRestricted, ApState::ActiveNavigate,
    ApState::Aborting, ApState::Aborted, ApState::Fault
};

static const char* kLightNames[] = { "Auto", "On", "Position", "Off" };
static const LightSwitchMode kLights[] = {
    LightSwitchMode::Auto, LightSwitchMode::On,
    LightSwitchMode::Parking, LightSwitchMode::Off
};

MockController::MockController(VirtualVehicle& vv) : vv_(vv) {}

void MockController::AddScenario(std::unique_ptr<ScenarioBase> s) {
    scenarios_.push_back(std::move(s));
}

// ---------------------------------------------------------------------------

void MockController::Draw() {
    ImGui::SetNextWindowPos(ImVec2(0, 0), ImGuiCond_Once);
    ImGui::SetNextWindowSize(ImVec2(480, 980), ImGuiCond_Once);
    ImGui::Begin("Mock Controller");

    DrawVehicleSection();
    ImGui::Separator();
    DrawAutopilotSection();
    ImGui::Separator();
    DrawLightingSection();
    ImGui::Separator();
    DrawBlinkerSection();
    ImGui::Separator();
    DrawBatterySection();
    ImGui::Separator();
    DrawTelltaleSection();
    ImGui::Separator();
    DrawScenarioSection();
    ImGui::Separator();
    DrawDebugSection();

    ImGui::End();
}

void MockController::DrawVehicleSection() {
    ImGui::TextUnformatted("Vehicle");
    if (ImGui::SliderFloat("Speed", &speedValue_, 0.0f, 250.0f)) {
        vv_.SetSpeed(speedValue_);
    }
    const char* kUnits[] = {"km", "mi"};
    if (ImGui::Combo("Unit", &unitIndex_, kUnits, 2)) {
        vv_.SetSpeedUnit(unitIndex_ == 0 ? SpeedUnit::Kmh : SpeedUnit::Mph);
    }

    ImGui::TextUnformatted("Gear:");
    ImGui::SameLine();
    for (int i = 0; i < 4; ++i) {
        if (i > 0) ImGui::SameLine();
        bool sel = (gearIndex_ == i);
        if (sel) ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.2f, 0.6f, 0.9f, 1.0f));
        if (ImGui::Button(kGearNames[i])) {
            gearIndex_ = i;
            vv_.SetGear(kGears[i]);
        }
        if (sel) ImGui::PopStyleColor();
    }

    // Speed limit: CAN carries just a number (DAS_fusedSpeedLimit, kph, 5-step).
    if (ImGui::SliderInt("Speed Limit", &speedLimit_, 0, 150, "%d")) {
        vv_.SetSpeedLimit(speedLimit_);
    }
    ImGui::SameLine();
    if (ImGui::Button("Off##limit")) {
        speedLimit_ = 0;
        vv_.SetSpeedLimit(0);   // 0 → sign hidden
    }
}

void MockController::DrawAutopilotSection() {
    ImGui::TextUnformatted("Autopilot");
    if (ImGui::Combo("AP State", &apStateIndex_, kApNames, 9)) {
        vv_.SetApState(kApStates[apStateIndex_]);
    }
    if (ImGui::SliderFloat("AP set speed", &apSetSpeed_, 0.0f, 200.0f, "%.0f")) {
        vv_.SetApSetSpeed(apSetSpeed_);
    }
    const char* kHands[] = {"none", "detected", "not-det", "visual",
                            "chime1", "chime2", "slowing", "struck-out"};
    if (ImGui::Combo("Hands-on", &apHandsOn_, kHands, 8)) {
        vv_.SetApHandsOn(apHandsOn_);
    }
}

void MockController::DrawLightingSection() {
    ImGui::TextUnformatted("Lighting");
    if (ImGui::Combo("Light Switch", &lightIndex_, kLightNames, 4)) {
        vv_.SetLightSwitch(kLights[lightIndex_]);
    }
    if (ImGui::Checkbox("Low Beam", &lowBeam_))   vv_.SetLowBeam(lowBeam_);
    ImGui::SameLine();
    if (ImGui::Checkbox("High Beam", &highBeam_)) vv_.SetHighBeam(highBeam_);
    ImGui::SameLine();
    if (ImGui::Checkbox("Auto High", &autoHighBeam_)) vv_.SetAutoHighBeam(autoHighBeam_);
    if (ImGui::Checkbox("Front Fog", &frontFog_)) vv_.SetFrontFog(frontFog_);
    ImGui::SameLine();
    if (ImGui::Checkbox("Rear Fog", &rearFog_))   vv_.SetRearFog(rearFog_);
    if (ImGui::Checkbox("Daylight (white theme)", &dayMode_)) vv_.SetDaylight(dayMode_);
}

void MockController::DrawBatterySection() {
    ImGui::TextUnformatted("Battery / Range");
    if (ImGui::SliderInt("SOC %", &batterySoc_, 0, 100)) vv_.SetBatterySoc(batterySoc_);
    if (ImGui::SliderInt("Range km", &rangeKm_, 0, 600)) vv_.SetRangeKm(rangeKm_);
}

void MockController::DrawTelltaleSection() {
    ImGui::TextUnformatted("Telltales / Warnings");
    if (ImGui::Checkbox("Brake (red)", &tBrake_))  vv_.SetBrakeFault(tBrake_);
    ImGui::SameLine();
    if (ImGui::Checkbox("ABS fault", &tAbs_))      vv_.SetAbsFault(tAbs_);
    ImGui::SameLine();
    if (ImGui::Checkbox("ABS active", &tAbsActive_)) vv_.SetAbsActive(tAbsActive_);
    if (ImGui::Checkbox("ESC active", &tEscA_))    vv_.SetEscActive(tEscA_);
    ImGui::SameLine();
    if (ImGui::Checkbox("ESC fault", &tEscF_))     vv_.SetEscFault(tEscF_);
    if (ImGui::Checkbox("Park brake on", &tParkOn_)) vv_.SetParkBrakeOn(tParkOn_);
    ImGui::SameLine();
    if (ImGui::Checkbox("Park fault", &tParkF_))   vv_.SetParkBrakeFault(tParkF_);
    if (ImGui::Checkbox("Traction OFF", &tTc_))    vv_.SetTractionOff(tTc_);

    const char* kTpms[] = {"none", "soft", "hard", "fault"};
    if (ImGui::Combo("TPMS", &tpmsLevel_, kTpms, 4)) vv_.SetTpms(tpmsLevel_);

    ImGui::TextUnformatted("Safety:");
    if (ImGui::Checkbox("Seatbelt", &tBelt_)) vv_.SetSeatbelt(tBelt_);
    ImGui::SameLine();
    if (ImGui::Checkbox("Door", &tDoor_))     vv_.SetDoorOpen(tDoor_);
    if (ImGui::Checkbox("FCW", &tFcw_))       vv_.SetFcw(tFcw_);
    ImGui::SameLine();
    if (ImGui::Checkbox("LDW", &tLdw_))       vv_.SetLdw(tLdw_);

    ImGui::TextUnformatted("Powertrain:");
    if (ImGui::Checkbox("Regen limited", &tRegen_)) vv_.SetRegenLimited(tRegen_);
    ImGui::SameLine();
    if (ImGui::Checkbox("Vehicle hold", &tHold_))   vv_.SetVehicleHold(tHold_);

    ImGui::TextUnformatted("Blind spot:");
    const char* kBs[] = {"none", "L1", "L2"};
    if (ImGui::Combo("Left##bs",  &bsLeft_,  kBs, 3)) vv_.SetBlindSpot(true,  bsLeft_);
    ImGui::SameLine();
    if (ImGui::Combo("Right##bs", &bsRight_, kBs, 3)) vv_.SetBlindSpot(false, bsRight_);

    if (ImGui::SliderFloat("Motor kW", &motorKw_, -250.0f, 250.0f, "%.0f")) {
        vv_.SetMotorPower(motorKw_);
    }
}

void MockController::DrawBlinkerSection() {
    ImGui::TextUnformatted("Blinkers");
    if (ImGui::Checkbox("Left", &leftBlink_))   vv_.SetLeftBlink(leftBlink_);
    ImGui::SameLine();
    if (ImGui::Checkbox("Right", &rightBlink_)) vv_.SetRightBlink(rightBlink_);
    ImGui::SameLine();
    if (ImGui::Checkbox("Hazard", &hazard_))    vv_.SetHazard(hazard_);
}

void MockController::DrawScenarioSection() {
    ImGui::TextUnformatted("Scenario");
    if (scenarios_.empty()) {
        ImGui::TextDisabled("No scenarios registered.");
        return;
    }
    std::vector<const char*> names;
    for (auto& s : scenarios_) names.push_back(s->Name());
    ImGui::Combo("##scenario", &scenarioIdx_, names.data(), (int)names.size());
    ImGui::SameLine();
    if (!scenarioRunning_) {
        if (ImGui::Button("Start")) scenarioRunning_ = true;
    } else {
        if (ImGui::Button("Stop"))  scenarioRunning_ = false;
    }
    if (scenarioRunning_ && scenarioIdx_ < (int)scenarios_.size()) {
        // Tick at ~30Hz (ImGui frame rate)
        scenarios_[scenarioIdx_]->OnTick(vv_, 1.0f / 30.0f);
    }
}

void MockController::DrawDebugSection() {
    ImGui::TextUnformatted("Debug");
    const auto& svc  = VehicleStateService::Instance();
    const auto& st   = svc.GetState();
    const auto& snap = svc.LastSnapshot();
    const auto& pf   = svc.Stats();

    // Bus alive indicators
    ImGui::TextColored(
        st.ptBusAlive ? ImVec4(0,1,0,1) : ImVec4(1,0,0,1),
        "PT Bus: %s", st.ptBusAlive ? "ALIVE" : "DEAD");
    ImGui::SameLine();
    ImGui::TextColored(
        st.vhBusAlive ? ImVec4(0,1,0,1) : ImVec4(1,0,0,1),
        "  VH Bus: %s", st.vhBusAlive ? "ALIVE" : "DEAD");

    ImGui::Separator();

    // Built VehicleState validity flags
    auto validColor = [](bool v) { return v ? ImVec4(0,1,0,1) : ImVec4(1,0.3f,0.3f,1); };
    ImGui::Text("VehicleState (GetState):");
    ImGui::TextColored(validColor(st.speedValid),
        "  speed %s = %.1f",  st.speedValid ? "VALID" : "INVALID", st.speed);
    ImGui::TextColored(validColor(st.gearValid),
        "  gear  %s = %d",    st.gearValid  ? "VALID" : "INVALID", (int)st.gear);
    ImGui::TextColored(validColor(st.apValid),
        "  ap    %s = %d",    st.apValid    ? "VALID" : "INVALID", (int)st.apState);
    ImGui::TextColored(validColor(st.speedLimitValid),
        "  limit %s = %d",    st.speedLimitValid ? "VALID" : "INVALID", st.speedLimit);

    ImGui::Separator();

    // Raw snapshot timestamps (age in ms) — use ImGui clock for display
    using Clock = std::chrono::steady_clock;
    using ms_t  = std::chrono::milliseconds;
    uint32_t now = static_cast<uint32_t>(
        std::chrono::duration_cast<ms_t>(
            Clock::now().time_since_epoch()).count());

    auto ageColor = [](uint32_t ts, uint32_t n) -> ImVec4 {
        if (ts == 0) return {1,0,0,1};
        uint32_t age = n - ts;
        return (age < 500) ? ImVec4(0,1,0,1) : ImVec4(1,0.5f,0,1);
    };
    auto ageMs = [](uint32_t ts, uint32_t n) -> uint32_t {
        return ts ? (n - ts) : 9999u;
    };

    ImGui::Text("Snapshot timestamps:");
    ImGui::TextColored(ageColor(snap.pt.UI_gpsVehicleSpeed_ts, now),
        "  speed_ts age=%ums  raw=%.1f",
        ageMs(snap.pt.UI_gpsVehicleSpeed_ts, now),
        snap.pt.UI_gpsVehicleSpeed);
    ImGui::TextColored(ageColor(snap.vh.DI_gear_ts, now),
        "  gear_ts  age=%ums  raw=%u",
        ageMs(snap.vh.DI_gear_ts, now),
        (unsigned)snap.vh.DI_gear);
    ImGui::TextColored(ageColor(snap.pt.DAS_autopilotState_ts, now),
        "  ap_ts    age=%ums  raw=%u",
        ageMs(snap.pt.DAS_autopilotState_ts, now),
        (unsigned)snap.pt.DAS_autopilotState);

    ImGui::Separator();
    ImGui::Text("Perf: decode=%uus build=%uus swap=%uus lvgl=%uus",
                pf.decode_us, pf.builder_us, pf.swap_us, pf.lvgl_us);
}
