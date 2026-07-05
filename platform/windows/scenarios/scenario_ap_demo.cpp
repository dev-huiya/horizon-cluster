#include "scenario_base.h"

// ---------------------------------------------------------------------------
// ScenarioAPDemo
//
// Highway cruise → AP Available → AP Engage (ActiveNominal)
// → speed limit active → AP TakeOver request → driver takes over
// → AP Aborted → loop
// ---------------------------------------------------------------------------

class ScenarioAPDemo : public ScenarioBase {
public:
    const char* Name() const override { return "AP Demo"; }

    void OnStart(VirtualVehicle& vv) override {
        elapsed_ = 0.0f;
        vv.SetSpeed(100.0f);
        vv.SetGear(Gear::Drive);
        vv.SetApState(ApState::Unavailable);
        vv.SetSpeedLimit(100);
        vv.SetLeftBlink(false);
        vv.SetRightBlink(false);
    }

    void OnTick(VirtualVehicle& vv, float dt) override {
        elapsed_ += dt;

        // 0–2s: cruising, AP unavailable
        if (elapsed_ < 2.0f) {
            vv.SetApState(ApState::Unavailable);
            vv.SetSpeed(100.0f);
        }
        // 2–4s: AP becomes available
        else if (elapsed_ < 4.0f) {
            vv.SetApState(ApState::Available);
        }
        // 4–6s: AP engaged — ActiveNominal
        else if (elapsed_ < 6.0f) {
            vv.SetApState(ApState::ActiveNominal);
        }
        // 6–10s: navigate mode
        else if (elapsed_ < 10.0f) {
            vv.SetApState(ApState::ActiveNavigate);
            vv.SetSpeed(110.0f);
        }
        // 10–12s: TakeOver request (e.g. construction zone)
        else if (elapsed_ < 12.0f) {
            vv.SetApState(ApState::Aborting);
            vv.SetSpeed(110.0f);
        }
        // 12–14s: Aborted, driver takes over
        else if (elapsed_ < 14.0f) {
            vv.SetApState(ApState::Aborted);
        }
        // 14–16s: back to Unavailable
        else if (elapsed_ < 16.0f) {
            vv.SetApState(ApState::Unavailable);
            vv.SetSpeed(100.0f);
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
std::unique_ptr<ScenarioBase> MakeScenarioAPDemo() {
    return std::make_unique<ScenarioAPDemo>();
}
