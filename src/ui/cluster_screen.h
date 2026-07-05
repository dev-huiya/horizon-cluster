#pragma once
#include "../vehicle/vehicle_state.h"
#include "lvgl.h"

// ---------------------------------------------------------------------------
// ClusterScreen — the single LVGL screen for the 1424x280 landscape cluster.
//
// Rules:
//   Create() is called once during LVGL init.
//   Update() is called every frame by LvglTask ONLY (Core1 / LVGL thread).
//   No other code may call LVGL APIs or modify widget state.
// ---------------------------------------------------------------------------

class ClusterScreen {
public:
    void Create(lv_obj_t* parent = nullptr);
    void Update(const VehicleState& state);

private:
    // Left blinker
    lv_obj_t* leftBlinkLabel_  = nullptr;

    // Speed (large center)
    lv_obj_t* speedLabel_      = nullptr;
    lv_obj_t* unitLabel_       = nullptr;

    // Right blinker
    lv_obj_t* rightBlinkLabel_ = nullptr;

    // Gear + AP (middle row)
    lv_obj_t* gearLabel_       = nullptr;
    lv_obj_t* apLabel_         = nullptr;

    // Speed limit
    lv_obj_t* limitLabel_      = nullptr;

    // Lights row
    lv_obj_t* lightLabel_      = nullptr;

    // Blinker animation state
    bool blinkPhase_ = false;
    uint32_t lastBlinkMs_ = 0;
    static constexpr uint32_t kBlinkIntervalMs = 500;

    // Debug overlay (bottom-left) — removed in production build
    lv_obj_t* dbgLabel_ = nullptr;
    uint32_t  dbgUpdateCount_ = 0;
};
