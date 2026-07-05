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

private:
    VirtualVehicle& vv_;

    // Widget state mirrors (not VehicleState — only for ImGui controls)
    float   speedValue_   = 0.0f;
    int     gearIndex_    = 0;   // 0=P,1=R,2=N,3=D
    int     apStateIndex_ = 0;
    int     lightIndex_   = 3;   // 0=Auto,1=On,2=Pos,3=Off
    bool    lowBeam_      = false;
    bool    highBeam_     = false;
    bool    leftBlink_    = false;
    bool    rightBlink_   = false;
    int     speedLimit_   = 0;
    int     scenarioIdx_  = 0;
    bool    scenarioRunning_ = false;

    std::vector<std::unique_ptr<ScenarioBase>> scenarios_;

    void DrawVehicleSection();
    void DrawAutopilotSection();
    void DrawLightingSection();
    void DrawBlinkerSection();
    void DrawScenarioSection();
    void DrawDebugSection();
};
