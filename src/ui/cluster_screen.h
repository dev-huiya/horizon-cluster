#pragma once
#include "../vehicle/vehicle_state.h"
#include "lvgl.h"

// ---------------------------------------------------------------------------
// ClusterScreen — single LVGL screen for the 1424x280 landscape cluster.
//
// 3-tier layout (widths 474 / 476 / 474, 10px inner padding):
//   LEFT   (0..474)   : 5x2 fixed telltale icon grid (no collapse)
//   CENTER (474..950) : speed (absolute screen-center x=712), km/h, turn signals,
//                       AP set-speed (left), road speed-limit sign (right),
//                       up to 6 safety icons (bottom)
//   RIGHT  (950..1424): range (km), battery bar (20% dividers), SOC %
//
// Rules:
//   Create() once during LVGL init; Update() every frame by LvglTask only.
//   Telltale icons are A8 silhouettes tinted via LVGL recolor.
// ---------------------------------------------------------------------------

class ClusterScreen {
public:
    void Create(lv_obj_t* parent = nullptr);
    void Update(const VehicleState& state);

private:
    void ApplyTheme(bool day);
    lv_obj_t* scr_ = nullptr;
    int lastTheme_ = -1;   // -1 none, 0 dark, 1 white

    // --- Center: speed / units / AP set-speed ---
    lv_obj_t* speedLabel_    = nullptr;
    lv_obj_t* unitLabel_     = nullptr;
    lv_obj_t* apSpeedNum_    = nullptr;   // AP max set-speed number (center-left)
    lv_obj_t* apMaxLabel_    = nullptr;   // "최대" label under it (blue)

    // --- Gear gallery (left area, animated carousel) ---
    lv_obj_t* gearView_       = nullptr;  // clipping viewport
    lv_obj_t* gearRow_        = nullptr;  // animated row of P/R/N/D
    lv_obj_t* gearItems_[4]   = {};
    lv_obj_t* gearFadeL_      = nullptr;
    lv_obj_t* gearFadeR_      = nullptr;
    int       lastGearIdx_    = -1;

    // --- Turn signals (center top corners, image-based) ---
    lv_obj_t* blinkLeft_  = nullptr;
    lv_obj_t* blinkRight_ = nullptr;

    // --- Road speed-limit sign (center-right, LVGL shapes) ---
    lv_obj_t* limitRing_   = nullptr;   // red disc + thin white outer outline
    lv_obj_t* limitInner_  = nullptr;   // white inner disc (leaves red ring)
    lv_obj_t* limitLabel_  = nullptr;   // number

    // --- Left telltale grid (fixed positions, tinted at runtime) ---
    // col1 (lighting)
    lv_obj_t* ttLowBeam_  = nullptr;
    lv_obj_t* ttHighBeam_ = nullptr;   // shared: high/auto/auto-standby (src swap)
    lv_obj_t* ttPosLamp_  = nullptr;
    lv_obj_t* ttFogFront_ = nullptr;
    lv_obj_t* ttFogRear_  = nullptr;
    // col2 (warning)
    lv_obj_t* ttBrake_ = nullptr;
    lv_obj_t* ttAbs_   = nullptr;   // fault (solid amber) / active (blink green)
    lv_obj_t* ttEsc_   = nullptr;   // active/fault (color)
    lv_obj_t* ttTc_    = nullptr;   // traction control off
    lv_obj_t* ttPark_  = nullptr;   // park-brake FAULT only (amber)

    // --- Center-bottom safety icons (6) ---
    lv_obj_t* sfParkOn_ = nullptr;  // park-brake engaged (red) — leftmost
    lv_obj_t* sfBelt_   = nullptr;
    lv_obj_t* sfDoor_   = nullptr;
    lv_obj_t* sfHold_   = nullptr;
    lv_obj_t* sfRegen_  = nullptr;
    lv_obj_t* sfTpms_   = nullptr;

    // --- Right: range / battery / SOC ---
    lv_obj_t* rangeNumLabel_  = nullptr;
    lv_obj_t* rangeUnitLabel_ = nullptr;
    lv_obj_t* batteryBar_     = nullptr;
    lv_obj_t* batDiv_[4]      = {};        // 20% divider lines (themed to bg)
    lv_obj_t* socNum_         = nullptr;   // SOC number (centred on bar)
    lv_obj_t* socUnit_        = nullptr;   // "%" beside it

    // Blinker animation
    bool     blinkPhase_   = false;
    uint32_t lastBlinkMs_  = 0;
    static constexpr uint32_t kBlinkIntervalMs = 500;

    uint32_t dbgUpdateCount_ = 0;
};
