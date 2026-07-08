#include "cluster_screen.h"
#include "formatters.h"
#include <cstdio>

// ---------------------------------------------------------------------------
// Generated assets (src/ui/generated/, from assets/ via tools/gen_assets.py).
// Fonts + A8 telltale silhouettes. C linkage (files compiled as C).
// ---------------------------------------------------------------------------
extern "C" {
    LV_FONT_DECLARE(pretendard_20);
    LV_FONT_DECLARE(pretendard_28);
    LV_FONT_DECLARE(pretendard_48);
    LV_FONT_DECLARE(pretendard_bold_56);

    LV_IMAGE_DECLARE(telltale_beam_low);
    LV_IMAGE_DECLARE(telltale_beam_high);
    LV_IMAGE_DECLARE(telltale_beam_auto);
    LV_IMAGE_DECLARE(telltale_beam_auto_standby);
    LV_IMAGE_DECLARE(telltale_position_lamp);
    LV_IMAGE_DECLARE(telltale_vehicle_hold);
    LV_IMAGE_DECLARE(telltale_regen_limited);
    LV_IMAGE_DECLARE(telltale_power_limited);
    LV_IMAGE_DECLARE(telltale_brake);
    LV_IMAGE_DECLARE(telltale_abs);
    LV_IMAGE_DECLARE(telltale_esc);
    LV_IMAGE_DECLARE(telltale_park);
    LV_IMAGE_DECLARE(telltale_tpms);
    LV_IMAGE_DECLARE(telltale_seatbelt);
    LV_IMAGE_DECLARE(telltale_door_open);
    LV_IMAGE_DECLARE(telltale_fcw);
    LV_IMAGE_DECLARE(telltale_lane_departure);
    LV_IMAGE_DECLARE(telltale_traction_off);
}

// ---------------------------------------------------------------------------
// Palette / geometry
// ---------------------------------------------------------------------------
namespace {

constexpr uint32_t kRed   = 0xE0302A;
constexpr uint32_t kAmber = 0xF09A1E;
constexpr uint32_t kGreen = 0x2EB84C;
constexpr uint32_t kBlue  = 0x2E7CE0;

constexpr int kScreenW = 1424;
constexpr int kScreenH = 280;
constexpr int kCenterX = kScreenW / 2;   // 712 — absolute speed center

// Left telltale grid
constexpr int kGridX0 = 10;    // col1 x
constexpr int kGridX1 = 62;    // col2 x
constexpr int kGridY[5] = {10, 62, 114, 166, 218};

uint32_t NowMs() { return lv_tick_get(); }

lv_color_t Col(uint32_t hex) { return lv_color_hex(hex); }

// Create a fixed-position A8 telltale icon (hidden until shown).
lv_obj_t* MakeIcon(lv_obj_t* parent, const lv_image_dsc_t* dsc, int x, int y) {
    lv_obj_t* o = lv_image_create(parent);
    lv_image_set_src(o, dsc);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_style_image_recolor_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_hidden(o, true);
    return o;
}

// Show/hide + tint a telltale.
void SetTell(lv_obj_t* o, bool on, uint32_t color) {
    if (!o) return;
    if (on) lv_obj_set_style_image_recolor(o, Col(color), 0);
    lv_obj_set_hidden(o, !on);
}

} // namespace

// ---------------------------------------------------------------------------
// Create
// ---------------------------------------------------------------------------

void ClusterScreen::Create(lv_obj_t* parent) {
    lv_obj_t* scr = parent ? parent : lv_scr_act();
    lv_obj_set_style_bg_color(scr, Col(0x111111), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, LV_PART_MAIN);

    // Shared text styles
    static lv_style_t stSpeed, stMed, stSmall, stGear, stBig;
    lv_style_init(&stSpeed); lv_style_set_text_color(&stSpeed, lv_color_white());
    lv_style_set_text_font(&stSpeed, &pretendard_bold_56);
    lv_style_init(&stBig);   lv_style_set_text_color(&stBig, lv_color_white());
    lv_style_set_text_font(&stBig, &pretendard_48);
    lv_style_init(&stMed);   lv_style_set_text_color(&stMed, lv_color_white());
    lv_style_set_text_font(&stMed, &pretendard_28);
    lv_style_init(&stSmall); lv_style_set_text_color(&stSmall, Col(0xAAAAAA));
    lv_style_set_text_font(&stSmall, &pretendard_20);
    lv_style_init(&stGear);  lv_style_set_text_color(&stGear, lv_color_white());
    lv_style_set_text_font(&stGear, &pretendard_28);

    // ---- CENTER: speed (absolute screen center) ----
    speedLabel_ = lv_label_create(scr);
    lv_obj_add_style(speedLabel_, &stSpeed, 0);
    lv_obj_set_width(speedLabel_, 320);
    lv_obj_set_style_text_align(speedLabel_, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(speedLabel_, kCenterX - 160, 44);
    lv_label_set_text(speedLabel_, "--");

    unitLabel_ = lv_label_create(scr);
    lv_obj_add_style(unitLabel_, &stSmall, 0);
    lv_obj_set_width(unitLabel_, 160);
    lv_obj_set_style_text_align(unitLabel_, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(unitLabel_, kCenterX - 80, 112);
    lv_label_set_text(unitLabel_, "");

    gearLabel_ = lv_label_create(scr);
    lv_obj_add_style(gearLabel_, &stGear, 0);
    lv_obj_set_width(gearLabel_, 120);
    lv_obj_set_style_text_align(gearLabel_, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(gearLabel_, kCenterX - 60, 148);
    lv_label_set_text(gearLabel_, "--");

    // AP set-speed (center-left, shown when AP active)
    apSpeedLabel_ = lv_label_create(scr);
    lv_obj_add_style(apSpeedLabel_, &stMed, 0);
    lv_obj_set_style_text_color(apSpeedLabel_, Col(kBlue), 0);
    lv_obj_set_pos(apSpeedLabel_, 486, 116);
    lv_label_set_text(apSpeedLabel_, "");

    // Turn signals (center top corners)
    leftBlinkLabel_ = lv_label_create(scr);
    lv_obj_add_style(leftBlinkLabel_, &stBig, 0);
    lv_obj_set_style_text_color(leftBlinkLabel_, Col(kGreen), 0);
    lv_obj_set_pos(leftBlinkLabel_, 486, 14);
    lv_label_set_text(leftBlinkLabel_, " ");

    rightBlinkLabel_ = lv_label_create(scr);
    lv_obj_add_style(rightBlinkLabel_, &stBig, 0);
    lv_obj_set_style_text_color(rightBlinkLabel_, Col(kGreen), 0);
    lv_obj_set_pos(rightBlinkLabel_, 908, 14);
    lv_label_set_text(rightBlinkLabel_, " ");

    // ---- CENTER-RIGHT: road speed-limit sign (LVGL shapes) ----
    // red disc + thin white outer outline
    limitRing_ = lv_obj_create(scr);
    lv_obj_remove_style_all(limitRing_);
    lv_obj_set_size(limitRing_, 88, 88);
    lv_obj_set_pos(limitRing_, 856, (kScreenH - 88) / 2);
    lv_obj_set_style_radius(limitRing_, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(limitRing_, Col(kRed), 0);
    lv_obj_set_style_bg_opa(limitRing_, LV_OPA_COVER, 0);
    lv_obj_set_style_outline_width(limitRing_, 2, 0);           // thin white outer line
    lv_obj_set_style_outline_color(limitRing_, lv_color_white(), 0);
    lv_obj_set_style_outline_opa(limitRing_, LV_OPA_COVER, 0);
    lv_obj_set_style_outline_pad(limitRing_, 1, 0);
    // white inner disc (leaves a thick red ring)
    limitInner_ = lv_obj_create(limitRing_);
    lv_obj_remove_style_all(limitInner_);
    lv_obj_set_size(limitInner_, 62, 62);
    lv_obj_set_style_radius(limitInner_, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(limitInner_, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(limitInner_, LV_OPA_COVER, 0);
    lv_obj_center(limitInner_);
    // number
    limitLabel_ = lv_label_create(limitInner_);
    lv_obj_add_style(limitLabel_, &stMed, 0);
    lv_obj_set_style_text_color(limitLabel_, lv_color_black(), 0);
    lv_label_set_text(limitLabel_, "");
    lv_obj_center(limitLabel_);
    lv_obj_set_hidden(limitRing_, true);

    // ---- LEFT: 5x2 telltale grid (fixed positions) ----
    // col1 (status)
    ttHold_    = MakeIcon(scr, &telltale_vehicle_hold,  kGridX0, kGridY[0]);
    ttBeam_    = MakeIcon(scr, &telltale_beam_low,      kGridX0, kGridY[1]);
    ttPosLamp_ = MakeIcon(scr, &telltale_position_lamp, kGridX0, kGridY[2]);
    ttRegen_   = MakeIcon(scr, &telltale_regen_limited, kGridX0, kGridY[3]);
    ttPower_   = MakeIcon(scr, &telltale_power_limited, kGridX0, kGridY[4]);
    // col2 (warning)
    ttBrake_ = MakeIcon(scr, &telltale_brake, kGridX1, kGridY[0]);
    ttAbs_   = MakeIcon(scr, &telltale_abs,   kGridX1, kGridY[1]);
    ttEsc_   = MakeIcon(scr, &telltale_esc,   kGridX1, kGridY[2]);
    ttPark_  = MakeIcon(scr, &telltale_park,  kGridX1, kGridY[3]);
    ttTpms_  = MakeIcon(scr, &telltale_tpms,  kGridX1, kGridY[4]);

    // ---- CENTER-BOTTOM: safety icons (5, centered on screen center) ----
    const int sfStep = 54, sfY = 224;
    const int sfX0 = kCenterX - 2 * sfStep - 24;  // center the 5-wide row
    sfBelt_ = MakeIcon(scr, &telltale_seatbelt,       sfX0 + 0 * sfStep, sfY);
    sfDoor_ = MakeIcon(scr, &telltale_door_open,      sfX0 + 1 * sfStep, sfY);
    sfFcw_  = MakeIcon(scr, &telltale_fcw,            sfX0 + 2 * sfStep, sfY);
    sfLdw_  = MakeIcon(scr, &telltale_lane_departure, sfX0 + 3 * sfStep, sfY);
    sfTc_   = MakeIcon(scr, &telltale_traction_off,   sfX0 + 4 * sfStep, sfY);

    // ---- RIGHT: range / battery / SOC ----
    rangeNumLabel_ = lv_label_create(scr);
    lv_obj_add_style(rangeNumLabel_, &stBig, 0);
    lv_obj_set_width(rangeNumLabel_, 150);
    lv_obj_set_style_text_align(rangeNumLabel_, LV_TEXT_ALIGN_RIGHT, 0);
    lv_obj_set_pos(rangeNumLabel_, 1010, 40);
    lv_label_set_text(rangeNumLabel_, "--");

    rangeUnitLabel_ = lv_label_create(scr);
    lv_obj_add_style(rangeUnitLabel_, &stSmall, 0);
    lv_obj_set_pos(rangeUnitLabel_, 1168, 66);
    lv_label_set_text(rangeUnitLabel_, "km");

    batteryBar_ = lv_bar_create(scr);
    lv_obj_set_size(batteryBar_, 354, 30);
    lv_obj_set_pos(batteryBar_, 1010, 112);
    lv_bar_set_range(batteryBar_, 0, 100);
    lv_obj_set_style_bg_color(batteryBar_, Col(0x333333), LV_PART_MAIN);
    lv_obj_set_style_bg_color(batteryBar_, Col(kGreen), LV_PART_INDICATOR);
    lv_obj_set_style_radius(batteryBar_, 4, LV_PART_MAIN);
    lv_obj_set_style_radius(batteryBar_, 4, LV_PART_INDICATOR);
    lv_bar_set_value(batteryBar_, 0, LV_ANIM_OFF);
    // 20% dividers (4 vertical white lines on top of the bar)
    for (int i = 1; i <= 4; ++i) {
        lv_obj_t* div = lv_obj_create(scr);
        lv_obj_remove_style_all(div);
        lv_obj_set_size(div, 2, 30);
        lv_obj_set_pos(div, 1010 + (354 * i) / 5, 112);
        lv_obj_set_style_bg_color(div, Col(0x111111), 0);
        lv_obj_set_style_bg_opa(div, LV_OPA_COVER, 0);
    }

    socLabel_ = lv_label_create(scr);
    lv_obj_add_style(socLabel_, &stMed, 0);
    lv_obj_set_width(socLabel_, 160);
    lv_obj_set_style_text_align(socLabel_, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(socLabel_, 1010 + 177 - 80, 150);
    lv_label_set_text(socLabel_, "-- %");
}

// ---------------------------------------------------------------------------
// Update
// ---------------------------------------------------------------------------

void ClusterScreen::Update(const VehicleState& s) {
    char buf[64];

    // --- Speed (absolute-centered, max 3 digits) ---
    if (s.speedValid) {
        snprintf(buf, sizeof(buf), "%d", static_cast<int>(s.speed + 0.5f));
        lv_label_set_text(speedLabel_, buf);
        lv_label_set_text(unitLabel_, UnitStr(s.speedUnit));
    } else {
        lv_label_set_text(speedLabel_, "--");
        lv_label_set_text(unitLabel_, "");
    }

    // --- Gear ---
    lv_label_set_text(gearLabel_, s.gearValid ? GearStr(s.gear) : "--");

    // --- AP set-speed (center-left, only when AP engaged) ---
    if (s.apValid && s.setSpeedValid &&
        (s.apState == ApState::ActiveNominal || s.apState == ApState::ActiveRestricted ||
         s.apState == ApState::ActiveNavigate)) {
        snprintf(buf, sizeof(buf), "AP %d", static_cast<int>(s.setSpeed + 0.5f));
        lv_label_set_text(apSpeedLabel_, buf);
    } else {
        lv_label_set_text(apSpeedLabel_, "");
    }

    // --- Road speed limit sign ---
    if (s.speedLimitValid) {
        snprintf(buf, sizeof(buf), "%d", s.speedLimit);
        lv_label_set_text(limitLabel_, buf);
        lv_obj_set_hidden(limitRing_, false);
    } else {
        lv_obj_set_hidden(limitRing_, true);
    }

    // --- Left grid: col1 (status) ---
    SetTell(ttHold_,    s.vehicleHold,  kGreen);
    // beam shared slot (one shape at a time)
    if (s.highBeam && !s.autoHighBeam) {
        lv_image_set_src(ttBeam_, &telltale_beam_high);          SetTell(ttBeam_, true, kBlue);
    } else if (s.highBeam && s.autoHighBeam) {
        lv_image_set_src(ttBeam_, &telltale_beam_auto);          SetTell(ttBeam_, true, kBlue);
    } else if (s.autoHighBeam) {
        lv_image_set_src(ttBeam_, &telltale_beam_auto_standby);  SetTell(ttBeam_, true, kGreen);
    } else if (s.lowBeam) {
        lv_image_set_src(ttBeam_, &telltale_beam_low);           SetTell(ttBeam_, true, kGreen);
    } else {
        SetTell(ttBeam_, false, kGreen);
    }
    SetTell(ttPosLamp_, s.lightSwitch == LightSwitchMode::Parking, kGreen);
    SetTell(ttRegen_,   s.regenLimited, kAmber);
    SetTell(ttPower_,   s.powerLimited, kAmber);

    // --- Left grid: col2 (warning) ---
    SetTell(ttBrake_, s.brakeFault, kRed);
    SetTell(ttAbs_,   s.absFault,   kAmber);
    SetTell(ttEsc_,   s.escActive || s.escFault, s.escFault ? kRed : kAmber);
    SetTell(ttPark_,  s.parkBrakeOn || s.parkBrakeFault, s.parkBrakeOn ? kRed : kAmber);
    SetTell(ttTpms_,  s.tpmsSoft || s.tpmsHard || s.tpmsFault, s.tpmsHard ? kRed : kAmber);

    // --- Center-bottom safety ---
    SetTell(sfBelt_, s.driverBeltUnbuckled || s.passengerBeltUnbuckled, kRed);
    SetTell(sfDoor_, s.doorOpen, kRed);
    SetTell(sfFcw_,  s.forwardCollisionWarn, kRed);
    SetTell(sfLdw_,  s.laneDeparture != LaneDepartureWarn::None, kAmber);
    SetTell(sfTc_,   s.tractionControlOff, kAmber);

    // --- Right: range / battery / SOC ---
    if (s.rangeValid) {
        snprintf(buf, sizeof(buf), "%d", static_cast<int>(s.rangeKm + 0.5f));
        lv_label_set_text(rangeNumLabel_, buf);
    } else {
        lv_label_set_text(rangeNumLabel_, "--");
    }
    if (s.batterySocValid) {
        lv_bar_set_value(batteryBar_, s.batterySoc, LV_ANIM_OFF);
        // low-battery color cue
        lv_obj_set_style_bg_color(batteryBar_,
            Col(s.batterySoc <= 15 ? kRed : (s.batterySoc <= 30 ? kAmber : kGreen)),
            LV_PART_INDICATOR);
        snprintf(buf, sizeof(buf), "%d %%", s.batterySoc);
        lv_label_set_text(socLabel_, buf);
    } else {
        lv_bar_set_value(batteryBar_, 0, LV_ANIM_OFF);
        lv_label_set_text(socLabel_, "-- %");
    }

    // --- Blinkers (500ms toggle) ---
    uint32_t now = NowMs();
    if (now - lastBlinkMs_ >= kBlinkIntervalMs) {
        blinkPhase_  = !blinkPhase_;
        lastBlinkMs_ = now;
    }
    lv_label_set_text(leftBlinkLabel_,  (s.leftBlink  && blinkPhase_) ? "<" : " ");
    lv_label_set_text(rightBlinkLabel_, (s.rightBlink && blinkPhase_) ? ">" : " ");

    // --- Console diagnostics (~1s) ---
    if (++dbgUpdateCount_ % 60 == 1) {
        fprintf(stderr,
            "[CLUSTER #%u] spd%s=%.0f gear%s=%d ap=%d soc%s=%d range%s=%.0f\n",
            dbgUpdateCount_,
            s.speedValid ? "+" : "-", s.speed,
            s.gearValid ? "+" : "-", static_cast<int>(s.gear),
            s.apValid,
            s.batterySocValid ? "+" : "-", s.batterySoc,
            s.rangeValid ? "+" : "-", s.rangeKm);
        fflush(stderr);
    }
}
