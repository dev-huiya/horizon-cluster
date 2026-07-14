#pragma once
#include "../virtual_vehicle/virtual_vehicle.h"
#include "../../../src/vehicle/vehicle_state.h"
#include <vector>
#include <memory>

// Forward declarations
class ScenarioBase;

// ---------------------------------------------------------------------------
// MockController — ImGui window rendered alongside the LVGL Cluster window.
//
// Sections:
//   Vehicle   — speed slider, gear buttons, speed limit presets
//   Autopilot — AP state combo
//   Lighting  — light switch combo, beam toggles
//   Blinkers  — left/right toggle
//   Scenario  — run coded scenarios via VirtualVehicle API
//   Debug     — bus alive indicators, perf stats
// ---------------------------------------------------------------------------

class MockController {
public:
    explicit MockController(VirtualVehicle& vv);

    // Register a scenario (takes ownership)
    void AddScenario(std::unique_ptr<ScenarioBase> scenario);

    // Call once per ImGui frame
    void Draw();

    // Light every telltale at once so the cluster layout can be checked for
    // overlaps. Picks the SOLID variant of each slot (abs/esc fault, TPMS hard)
    // rather than the blinking one, so a screenshot never catches an "off" beat.
    void ApplyLayoutCheck(int variant = 1);

private:
    VirtualVehicle& vv_;

    // Widget state mirrors (not VehicleState — only for ImGui controls)
    float   speedValue_   = 0.0f;
    int     gearIndex_    = 0;   // 0=P,1=R,2=N,3=D
    int     apStateIndex_ = 0;
    int     lightIndex_   = 3;   // 0=Auto,1=On,2=Pos,3=Off
    int     unitIndex_    = 0;   // 0=km, 1=mi
    bool    dayMode_      = false;  // UI_isSunUp → white theme
    bool    lowBeam_      = false;
    bool    highBeam_     = false;
    bool    autoHighBeam_ = false;
    bool    frontFog_     = false;
    bool    rearFog_      = false;
    bool    leftBlink_    = false;
    bool    rightBlink_   = false;
    bool    hazard_       = false;
    int     speedLimit_   = 0;
    int     scenarioIdx_  = 0;
    bool    scenarioRunning_ = false;

    // Battery / range / AP extras
    int     batterySoc_  = 80;
    int     rangeKm_     = 350;
    float   apSetSpeed_  = 100.0f;
    int     apHandsOn_   = 0;

    // Telltale / warning toggles
    bool    tBrake_ = false, tAbs_ = false, tAbsActive_ = false, tEscA_ = false, tEscF_ = false;
    bool    tParkOn_ = false, tParkF_ = false, tTc_ = false;
    int     tpmsLevel_ = 0;   // 0=none,1=soft,2=hard,3=fault
    bool    tBelt_ = false, tDoor_ = false;
    bool    tRegen_ = false, tHold_ = false;
    int     bsLeft_ = 0, bsRight_ = 0;   // blind spot 0=none,1=L1,2=L2
    float   motorKw_ = 0.0f;             // motor power gauge

    // Set by the TESLA_LAYOUT_CHECK env var; applied on the first Draw() so the
    // capture tooling can light everything without driving the ImGui widgets.
    // TESLA_LAYOUT_DAY=1 additionally forces the white (daylight) theme, which is
    // how the README hero shot is produced.
    int     layoutCheckPending_ = 0;   // 0 = off, else the variant to apply
    bool    layoutCheckDay_     = false;
    int     layoutCheckBs_      = 0;   // TESLA_LAYOUT_BS: 0=off, 1=L1 both, 2=L2 both

    std::vector<std::unique_ptr<ScenarioBase>> scenarios_;

    void DrawVehicleSection();
    void DrawAutopilotSection();
    void DrawLightingSection();
    void DrawBlinkerSection();
    void DrawBatterySection();
    void DrawTelltaleSection();
    void DrawScenarioSection();
    void DrawDebugSection();
};
