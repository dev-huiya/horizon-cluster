#include "scenario_base.h"

// ---------------------------------------------------------------------------
// ScenarioNormalDrive
//
// Idle → Park
//   → gear D
//   → speed ramp 0→80 km/h over ~6s
//   → left blink on
//   → right blink off
//   → blink off
//   → brake / slow to stop
//   → gear P
//   → loop
// ---------------------------------------------------------------------------

class ScenarioNormalDrive : public ScenarioBase {
public:
    const char* Name() const override { return "Normal Drive"; }

    void OnStart(VirtualVehicle& vv) override {
        elapsed_ = 0.0f;
        vv.SetGear(Gear::Park);
        vv.SetSpeed(0.0f);
        vv.SetApState(ApState::Unavailable);
        vv.SetLeftBlink(false);
        vv.SetRightBlink(false);
        vv.SetSpeedLimit(80);
        vv.SetLightSwitch(LightSwitchMode::Auto);
    }

    void OnTick(VirtualVehicle& vv, float dt) override {
        elapsed_ += dt;

        // Phase 0–1s: idle in Park
        if (elapsed_ < 1.0f) {
            vv.SetGear(Gear::Park);
            vv.SetSpeed(0.0f);
        }
        // Phase 1–1.5s: shift to Drive
        else if (elapsed_ < 1.5f) {
            vv.SetGear(Gear::Drive);
        }
        // Phase 1.5–7.5s: ramp speed 0→80 km/h
        else if (elapsed_ < 7.5f) {
            float t = (elapsed_ - 1.5f) / 6.0f;
            vv.SetSpeed(t * 80.0f);
        }
        // Phase 7.5–9.5s: cruise 80 km/h, left blink on
        else if (elapsed_ < 9.5f) {
            vv.SetSpeed(80.0f);
            vv.SetLeftBlink(true);
        }
        // Phase 9.5–11s: blink off
        else if (elapsed_ < 11.0f) {
            vv.SetLeftBlink(false);
        }
        // Phase 11–15s: coast/brake 80→0 km/h
        else if (elapsed_ < 15.0f) {
            float t = 1.0f - (elapsed_ - 11.0f) / 4.0f;
            vv.SetSpeed(t * 80.0f);
        }
        // Phase 15–16s: shift to Park
        else if (elapsed_ < 16.0f) {
            vv.SetSpeed(0.0f);
            vv.SetGear(Gear::Park);
        }
        // Loop
        else {
            elapsed_ = 0.0f;
        }
    }

private:
    float elapsed_ = 0.0f;
};

// Factory
#include <memory>
std::unique_ptr<ScenarioBase> MakeScenarioNormalDrive() {
    return std::make_unique<ScenarioNormalDrive>();
}
