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

// Independent blink-phase timer. Starts ticking (in the ON phase) the instant
// `cond` transitions from false to true, instead of syncing to a shared
// always-running clock — that's what caused newly-activated signals to
// occasionally flash briefly or appear "off" for a moment (whatever phase the
// shared clock happened to be in). When `cond` is false the timer is idle
// (no background ticking), so every activation starts from a clean, visible
// "on" beat.
struct BlinkTimer {
    bool     active_  = false;
    uint32_t startMs_ = 0;
    bool Tick(bool cond, uint32_t nowMs, uint32_t intervalMs) {
        if (!cond) { active_ = false; return false; }
        if (!active_) { active_ = true; startMs_ = nowMs; }
        return ((nowMs - startMs_) / intervalMs) % 2 == 0;
    }
};

class ClusterScreen {
public:
    void Create(lv_obj_t* parent = nullptr);
    void Update(const VehicleState& state);

private:
    void ApplyTheme(bool day);
    lv_obj_t* scr_ = nullptr;
    int lastTheme_ = -1;   // -1 none, 0 dark, 1 white

    // --- Center: speed / units / AP set-speed ---
    lv_obj_t* speedRow_      = nullptr;   // 3 fixed-width digit columns
    lv_obj_t* speedDigit_[3] = {};
    lv_obj_t* speedDash_     = nullptr;   // "--" when speed invalid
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

    // --- Motor-power gauge (left area; cross-fades with the gear) ---
    lv_obj_t* motorBar_    = nullptr;   // symmetrical bar (±kW)
    lv_obj_t* motorZero_   = nullptr;   // centre 0 marker
    lv_obj_t* motorNum_    = nullptr;   // kW number
    lv_obj_t* motorUnit_   = nullptr;   // "kW"

    // --- Side-approach warning (screen-edge red gradients) ---
    lv_obj_t* warnLeft_  = nullptr;
    lv_obj_t* warnRight_ = nullptr;
    // enter/exit animation state per side (slide-out from edge + fade)
    struct EdgeAnim { BlindSpotWarn level = BlindSpotWarn::None; bool shown = false; uint32_t animMs = 0; };
    EdgeAnim warnL_, warnR_;

    // Blink timing — each independent blinking signal gets its own timer (see
    // BlinkTimer above) so they never fight over a shared phase clock. Turn
    // signals (left/right/hazard) intentionally share ONE timer so they stay
    // perfectly in sync with each other.
    BlinkTimer turnSignalBlink_;   // left + right + hazard (shared, must stay in sync)
    BlinkTimer absBlink_;
    BlinkTimer escBlink_;
    BlinkTimer tpmsBlink_;
    BlinkTimer limitBlink_;        // overspeed → speed-limit sign flashes
    static constexpr uint32_t kBlinkIntervalMs = 500;

    // Gear transient: D/R fade in ~2s then out; P/N stay. Motor gauge shows when hidden.
    uint32_t lastGearChangeMs_ = 0;
    bool     gearShown_        = true;
    static constexpr uint32_t kGearHoldMs = 2000;

    uint32_t dbgUpdateCount_ = 0;
};
