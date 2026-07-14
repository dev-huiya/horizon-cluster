#pragma once
#include "../vehicle/vehicle_state.h"
#include "lvgl.h"

// ---------------------------------------------------------------------------
// ClusterScreen — single LVGL screen for the 1424x280 landscape cluster.
//
// Layout (rescaled 2026-07: the physical panel reads far smaller than the sim did,
// so every glyph grew 1.3x, the speed 1.2x, and the icons went 44px -> 58px):
//
//   LEFT   : 2x4 telltale grid (was 2x5 — dropped a row to fit the bigger icons)
//            + gear carousel / motor-power gauge (they cross-fade in the same box)
//   CENTER : speed at the absolute screen centre (x=712), km/h beneath it,
//            turn signals top, AP set-speed left, road speed-limit sign right,
//            and telltales split into two bands:
//              top    (between the turn signals) — checked while driving
//              bottom (flanking the km/h unit)   — checked when stopped
//   RIGHT  : range, battery bar (20% dividers), SOC %
//
// Two slots are shared by mutually-rare states, resolved fault-first:
//   stability   : escFault > escActive(blink) > tractionControlOff
//   park/brake  : brakeFault > parkBrakeFault > parkBrakeOn
//
// The bottom telltales sit either side of the km/h unit rather than on their own
// row: at 137px the speed digits leave no room for a separate band.
//
// Rules:
//   Create() once during LVGL init; Update() every frame by LvglTask only.
//   Telltale icons are A8 silhouettes tinted via LVGL recolor, drawn 1:1.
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

    // --- Left telltale grid, 2 cols x 4 rows (fixed positions, tinted at runtime) ---
    // col1 (lighting)
    lv_obj_t* ttLowBeam_  = nullptr;
    lv_obj_t* ttHighBeam_ = nullptr;   // shared: high/auto/auto-standby (src swap)
    lv_obj_t* ttPosLamp_  = nullptr;
    lv_obj_t* ttFogFront_ = nullptr;
    // col2 (warning / powertrain)
    lv_obj_t* ttRegen_     = nullptr;  // regen limited (moved here from the centre)
    lv_obj_t* ttAbs_       = nullptr;  // fault (solid amber) / active (blink green)
    lv_obj_t* ttStability_ = nullptr;  // shared: ESC fault/active + traction-off (src swap)
    lv_obj_t* ttFogRear_   = nullptr;

    // --- Center-top telltales (between the turn signals — the driving band) ---
    lv_obj_t* ctTpms_ = nullptr;
    lv_obj_t* ctBelt_ = nullptr;
    lv_obj_t* ctHold_ = nullptr;

    // --- Center-bottom telltales (flanking the km/h unit — the stopped band) ---
    lv_obj_t* cbParkBrake_ = nullptr;  // shared: brake fault / park fault / park engaged
    lv_obj_t* cbDoor_      = nullptr;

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
