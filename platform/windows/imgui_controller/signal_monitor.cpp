#include "signal_monitor.h"
#include "../../../src/vehicle/vehicle_state_service.h"
#include "imgui.h"
#include <cstdio>
#include <chrono>

static uint32_t NowMs() {
    using Clock = std::chrono::steady_clock;
    using ms    = std::chrono::milliseconds;
    return static_cast<uint32_t>(
        std::chrono::duration_cast<ms>(Clock::now().time_since_epoch()).count());
}

void SignalMonitor::Draw() {
    ImGui::SetNextWindowPos(ImVec2(0, 790), ImGuiCond_Once);
    ImGui::SetNextWindowSize(ImVec2(480, 400), ImGuiCond_Once);
    ImGui::Begin("Signal Monitor (Last Snapshot)");

    const auto& snap = VehicleStateService::Instance().LastSnapshot();
    uint32_t    now  = NowMs();

    auto row = [&](const char* name, auto val, uint32_t ts) {
        uint32_t age = (ts > 0) ? (now - ts) : 9999;
        ImGui::TableSetColumnIndex(0); ImGui::TextUnformatted(name);
        ImGui::TableSetColumnIndex(1);
        char vbuf[32];
        snprintf(vbuf, sizeof(vbuf), "%g", (double)val);
        ImGui::TextUnformatted(vbuf);
        ImGui::TableSetColumnIndex(2);
        if (ts == 0) ImGui::TextDisabled("never");
        else {
            ImGui::TextColored(age < 500 ? ImVec4(0,1,0,1) : ImVec4(1,0.5f,0,1),
                               "%u ms ago", age);
        }
    };

    if (ImGui::BeginTable("pt_snap", 3,
            ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
        ImGui::TableSetupColumn("Signal");
        ImGui::TableSetupColumn("Value");
        ImGui::TableSetupColumn("Age");
        ImGui::TableHeadersRow();

        ImGui::TableNextRow(); row("UI_gpsVehicleSpeed",    snap.pt.UI_gpsVehicleSpeed,    snap.pt.UI_gpsVehicleSpeed_ts);
        ImGui::TableNextRow(); row("UI_mapSpeedLimitUnits", snap.pt.UI_mapSpeedLimitUnits,  snap.pt.UI_mapSpeedLimitUnits_ts);
        ImGui::TableNextRow(); row("DI_gear",               snap.vh.DI_gear,                snap.vh.DI_gear_ts);
        ImGui::TableNextRow(); row("DAS_autopilotState",    snap.pt.DAS_autopilotState,     snap.pt.DAS_autopilotState_ts);
        ImGui::TableNextRow(); row("DAS_fusedSpeedLimit",   snap.pt.DAS_fusedSpeedLimit,    snap.pt.DAS_fusedSpeedLimit_ts);
        ImGui::TableNextRow(); row("VCFRONT_turnSignalLeft",snap.vh.VCFRONT_turnSignalLeftStatus,  snap.vh.VCFRONT_turnSignalLeftStatus_ts);
        ImGui::TableNextRow(); row("VCFRONT_turnSignalRight",snap.vh.VCFRONT_turnSignalRightStatus, snap.vh.VCFRONT_turnSignalRightStatus_ts);
        ImGui::TableNextRow(); row("UI_lightSwitch",        snap.vh.UI_lightSwitch,         snap.vh.UI_lightSwitch_ts);
        ImGui::TableNextRow(); row("VCFRONT_lowBeam",       snap.vh.VCFRONT_lowBeamLeftStatus,  snap.vh.VCFRONT_lowBeamLeftStatus_ts);
        ImGui::TableNextRow(); row("VCFRONT_highBeam",      snap.vh.VCFRONT_highBeamLeftStatus, snap.vh.VCFRONT_highBeamLeftStatus_ts);

        ImGui::EndTable();
    }
    ImGui::End();
}
