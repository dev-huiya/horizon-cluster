#include "cluster_screen.h"
#include "formatters.h"
#include <cstdio>
#include <cstring>
#include <cmath>
#include <initializer_list>

// ---------------------------------------------------------------------------
// Generated assets (src/ui/generated/, from assets/ via tools/gen_assets.py).
// Fonts + A8 telltale silhouettes. C linkage (files compiled as C).
// ---------------------------------------------------------------------------
extern "C" {
    LV_FONT_DECLARE(pretendard_20);
    LV_FONT_DECLARE(pretendard_24);
    LV_FONT_DECLARE(pretendard_28);
    LV_FONT_DECLARE(pretendard_36);
    LV_FONT_DECLARE(pretendard_62);
    LV_FONT_DECLARE(pretendard_bold_29);
    LV_FONT_DECLARE(pretendard_bold_47);
    LV_FONT_DECLARE(pretendard_bold_37);
    LV_FONT_DECLARE(pretendard_bold_48);
    LV_FONT_DECLARE(pretendard_bold_114);

    LV_IMAGE_DECLARE(telltale_beam_low);
    LV_IMAGE_DECLARE(telltale_beam_high);
    LV_IMAGE_DECLARE(telltale_beam_auto);
    LV_IMAGE_DECLARE(telltale_position_lamp);
    LV_IMAGE_DECLARE(telltale_vehicle_hold);
    LV_IMAGE_DECLARE(telltale_regen_limited);
    LV_IMAGE_DECLARE(telltale_fog_front);
    LV_IMAGE_DECLARE(telltale_fog_rear);
    LV_IMAGE_DECLARE(telltale_brake);
    LV_IMAGE_DECLARE(telltale_abs);
    LV_IMAGE_DECLARE(telltale_esc);
    LV_IMAGE_DECLARE(telltale_park);
    LV_IMAGE_DECLARE(telltale_park_fault);
    LV_IMAGE_DECLARE(telltale_tpms);
    LV_IMAGE_DECLARE(telltale_seatbelt);
    LV_IMAGE_DECLARE(telltale_door_open);
    LV_IMAGE_DECLARE(telltale_traction_off);
    LV_IMAGE_DECLARE(telltale_turn_left);
    LV_IMAGE_DECLARE(telltale_turn_right);
}

// ---------------------------------------------------------------------------
// Palette / geometry
// ---------------------------------------------------------------------------
namespace {

constexpr uint32_t kRed   = 0xE0302A;
constexpr uint32_t kAmber = 0xF09A1E;
constexpr uint32_t kGreen = 0x2EB84C;
constexpr uint32_t kBlue  = 0x2E7CE0;
constexpr uint32_t kGrey  = 0x9B9B9B;  // auto high beam standby (waiting)
constexpr uint32_t kHold  = 0x88898B;  // vehicle hold active

// Theme tokens (bg + neutral text/gear/battery). Semantic warning colours
// (red/amber/green/blue) and the speed-limit sign stay constant across themes.
struct ClusterTheme {
    uint32_t bg, textMain, textDim, gearActive, gearDim, batEmpty, batFull;
};
constexpr ClusterTheme kDark  = {0x111111, 0xFFFFFF, 0xD8D8D8, 0xFFFFFF, 0x4A4A4A, 0x555555, 0xFFFFFF};
constexpr ClusterTheme kWhite = {0xF2F2F2, 0x1A1A1A, 0x555555, 0x1A1A1A, 0xB8B8B8, 0xC8C8C8, 0x333333};

// Style handles (set in Create) so ApplyTheme can retint shared text styles.
lv_style_t *g_stSpeed = nullptr, *g_stBig = nullptr, *g_stMed = nullptr,
           *g_stSmall = nullptr, *g_stGear = nullptr;
const ClusterTheme* g_theme = &kDark;

constexpr int kScreenW = 1424;
constexpr int kScreenH = 280;
constexpr int kCenterX = kScreenW / 2;   // 712 — absolute speed center

// Left telltale grid
constexpr int kGridX0 = 10;    // col1 x
constexpr int kGridX1 = 62;    // col2 x
constexpr int kGridY[5] = {10, 62, 114, 166, 218};

// Gear gallery (left area, right of the icon columns)
constexpr int kGearViewX = 132, kGearViewY = 92, kGearViewW = 280, kGearViewH = 96;
constexpr int kGearStep  = 56;   // spacing between P/R/N/D
constexpr int kGearFadeW = 60;   // edge fade: only current +/-1 stay clear, rest fade
int GearRowTargetX(int idx) { return kGearViewW / 2 - (idx * kGearStep + kGearStep / 2); }

// lv_anim exec callbacks: slide the gear row, and scale a gear item (256 = 100%).
void GearAnimX(void* obj, int32_t v) { lv_obj_set_x(static_cast<lv_obj_t*>(obj), v); }
void GearAnimScale(void* obj, int32_t v) {
    lv_obj_t* o = static_cast<lv_obj_t*>(obj);
    lv_obj_set_style_transform_scale_x(o, v, 0);
    lv_obj_set_style_transform_scale_y(o, v, 0);
}
// Fade an object's opacity (used to cross-fade the gear and the motor gauge).
void GearAnimOpa(void* obj, int32_t v) {
    lv_obj_set_style_opa(static_cast<lv_obj_t*>(obj), (lv_opa_t)v, 0);
}

// Motor gauge — regen −80 kW .. power +350 kW, mapped through a NON-LINEAR
// (sqrt) curve so the common low-power range fills a lot of the bar. The bar
// uses internal units (regen side kBarRegen, power side kBarPower) so the "0"
// sits at kBarRegen/(kBarRegen+kBarPower) = 25% from the left.
constexpr int   kRegenMaxKw = 80;
constexpr int   kPowerMaxKw = 350;
constexpr int   kBarRegen   = 100;   // internal bar units, regen (left of 0)
constexpr int   kBarPower   = 300;   // internal bar units, power (right of 0)
constexpr float kMotorZeroFrac = kBarRegen / float(kBarRegen + kBarPower);  // 0.25
constexpr float k2Pi = 6.28318531f;

int MotorBarValue(float kw) {   // sqrt curve → low kW visually expanded
    if (kw >= 0.0f) {
        float f = kw > kPowerMaxKw ? 1.0f : kw / kPowerMaxKw;
        return static_cast<int>(kBarPower * std::sqrt(f));
    }
    float f = -kw > kRegenMaxKw ? 1.0f : -kw / kRegenMaxKw;
    return -static_cast<int>(kBarRegen * std::sqrt(f));
}
void StartAnim(lv_obj_t* var, lv_anim_exec_xcb_t cb, int32_t from, int32_t to) {
    lv_anim_t a; lv_anim_init(&a);
    lv_anim_set_var(&a, var);
    lv_anim_set_exec_cb(&a, cb);
    lv_anim_set_values(&a, from, to);
    lv_anim_set_duration(&a, 320);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
    lv_anim_start(&a);
}

uint32_t NowMs() { return lv_tick_get(); }

lv_color_t Col(uint32_t hex) { return lv_color_hex(hex); }

// Y offset (for LV_ALIGN_CENTER) that puts the visual centre of a DIGIT at the
// centre of the parent, independent of font. Label box-centring alone is off
// because digits sit high in the line box (no descender + accent space on top),
// so it differs per font size. Uses the '0' glyph's real ink box + font metrics.
int DigitCenterOffset(const lv_font_t* f) {
    lv_font_glyph_dsc_t g;
    if (!lv_font_get_glyph_dsc(f, &g, '0', 0)) return 0;
    return f->base_line + g.ofs_y + g.box_h / 2 - f->line_height / 2;
}

// Widest digit advance in a font — used for fixed-width speed columns.
int MaxDigitAdvance(const lv_font_t* f) {
    int maxW = 0;
    lv_font_glyph_dsc_t g;
    for (uint32_t c = '0'; c <= '9'; ++c) {
        if (lv_font_get_glyph_dsc(f, &g, c, 0)) {
            int w = static_cast<int>(g.adv_w);
            if (w > maxW) maxW = w;
        }
    }
    return maxW > 0 ? maxW : static_cast<int>(f->line_height);
}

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

// Show/hide + tint a telltale, optionally flashing in sync with `phase`
// (same 500ms cadence as the turn signals). When `blink` is false this is
// identical to SetTell().
void SetTellBlink(lv_obj_t* o, bool on, uint32_t color, bool blink, bool phase) {
    if (!o) return;
    bool visible = on && (!blink || phase);
    if (on) lv_obj_set_style_image_recolor(o, Col(color), 0);
    lv_obj_set_hidden(o, !visible);
}

} // namespace

// ---------------------------------------------------------------------------
// Create
// ---------------------------------------------------------------------------

void ClusterScreen::Create(lv_obj_t* parent) {
    lv_obj_t* scr = parent ? parent : lv_scr_act();
    scr_ = scr;
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, LV_PART_MAIN);

    // Shared text styles
    static lv_style_t stSpeed, stMed, stSmall, stGear, stBig;
    lv_style_init(&stSpeed); lv_style_set_text_color(&stSpeed, lv_color_white());
    lv_style_set_text_font(&stSpeed, &pretendard_bold_114);  // 56 * 1.35 * 1.5
    lv_style_init(&stBig);   lv_style_set_text_color(&stBig, lv_color_white());
    lv_style_set_text_font(&stBig, &pretendard_62);          // range number (48 * 1.3)
    lv_style_init(&stMed);   lv_style_set_text_color(&stMed, lv_color_white());
    lv_style_set_text_font(&stMed, &pretendard_36);          // SOC number (28 * 1.3)
    lv_style_init(&stSmall); lv_style_set_text_color(&stSmall, Col(0xD8D8D8));
    lv_style_set_text_font(&stSmall, &pretendard_20);
    lv_style_init(&stGear);  lv_style_set_text_color(&stGear, lv_color_white());
    lv_style_set_text_font(&stGear, &pretendard_28);
    // Speed-limit / AP-max number — bold, larger (36 * 1.3)
    static lv_style_t stLimit;
    lv_style_init(&stLimit); lv_style_set_text_font(&stLimit, &pretendard_bold_47);

    // Expose shared styles so ApplyTheme() can retint them.
    g_stSpeed = &stSpeed; g_stBig = &stBig; g_stMed = &stMed;
    g_stSmall = &stSmall; g_stGear = &stGear;

    // ---- CENTER: speed (screen-centred group, fixed-width per digit) ----
    const int kSpeedColW = MaxDigitAdvance(&pretendard_bold_114);
    speedRow_ = lv_obj_create(scr);
    lv_obj_remove_style_all(speedRow_);
    lv_obj_set_size(speedRow_, kSpeedColW * 3, lv_font_get_line_height(&pretendard_bold_114));
    lv_obj_align(speedRow_, LV_ALIGN_CENTER, 0, 0);
    for (int i = 0; i < 3; ++i) {
        speedDigit_[i] = lv_label_create(speedRow_);
        lv_obj_add_style(speedDigit_[i], &stSpeed, 0);
        lv_obj_set_width(speedDigit_[i], kSpeedColW);
        lv_obj_set_style_text_align(speedDigit_[i], LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_align(speedDigit_[i], LV_ALIGN_LEFT_MID, i * kSpeedColW, 0);
        lv_label_set_text(speedDigit_[i], "");
    }
    lv_obj_set_hidden(speedRow_, true);

    speedDash_ = lv_label_create(scr);
    lv_obj_add_style(speedDash_, &stSpeed, 0);
    lv_obj_set_width(speedDash_, kSpeedColW * 3);
    lv_obj_set_style_text_align(speedDash_, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(speedDash_, LV_ALIGN_CENTER, 0, 0);
    lv_label_set_text(speedDash_, "--");

    unitLabel_ = lv_label_create(scr);
    lv_obj_add_style(unitLabel_, &stSmall, 0);
    lv_obj_set_style_text_font(unitLabel_, &pretendard_24, 0);   // speed unit (20 * 1.2)
    lv_obj_set_width(unitLabel_, 192);    // 160 * 1.2
    lv_obj_set_style_text_align(unitLabel_, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(unitLabel_, LV_ALIGN_CENTER, 0, 55);   // just below the centred number
    lv_label_set_text(unitLabel_, "");

    // ---- LEFT: gear gallery (carousel, right of the icon columns) ----
    gearView_ = lv_obj_create(scr);
    lv_obj_remove_style_all(gearView_);
    lv_obj_set_pos(gearView_, kGearViewX, kGearViewY);
    lv_obj_set_size(gearView_, kGearViewW, kGearViewH);
    lv_obj_set_scrollbar_mode(gearView_, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_scroll_dir(gearView_, LV_DIR_NONE);
    gearRow_ = lv_obj_create(gearView_);
    lv_obj_remove_style_all(gearRow_);
    lv_obj_set_size(gearRow_, kGearStep * 4, kGearViewH);
    lv_obj_set_y(gearRow_, 0);
    static const char* kGearGlyph[4] = {"P", "R", "N", "D"};
    for (int i = 0; i < 4; ++i) {
        gearItems_[i] = lv_label_create(gearRow_);
        lv_obj_add_style(gearItems_[i], &stGear, 0);
        lv_obj_set_width(gearItems_[i], kGearStep);
        lv_obj_set_style_text_align(gearItems_[i], LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_align(gearItems_[i], LV_ALIGN_LEFT_MID, i * kGearStep, 0);
        lv_obj_set_style_transform_pivot_x(gearItems_[i], LV_PCT(50), 0);  // scale from center
        lv_obj_set_style_transform_pivot_y(gearItems_[i], LV_PCT(50), 0);
        lv_obj_set_style_transform_scale_x(gearItems_[i], LV_SCALE_NONE, 0);
        lv_obj_set_style_transform_scale_y(gearItems_[i], LV_SCALE_NONE, 0);
        lv_label_set_text(gearItems_[i], kGearGlyph[i]);
    }
    // edge fade (transparent gradient) to give the gallery look
    auto makeFade = [&](int x, bool leftToOpaque) {
        lv_obj_t* f = lv_obj_create(gearView_);
        lv_obj_remove_style_all(f);
        lv_obj_set_pos(f, x, 0);
        lv_obj_set_size(f, kGearFadeW, kGearViewH);
        lv_obj_set_style_bg_opa(f, LV_OPA_COVER, 0);   // enable the bg fill
        lv_obj_set_style_bg_color(f, Col(0x111111), 0);
        lv_obj_set_style_bg_grad_dir(f, LV_GRAD_DIR_HOR, 0);
        lv_obj_set_style_bg_grad_color(f, Col(0x111111), 0);
        lv_obj_set_style_bg_main_opa(f, (lv_opa_t)(leftToOpaque ? LV_OPA_COVER : LV_OPA_TRANSP), 0);
        lv_obj_set_style_bg_grad_opa(f, (lv_opa_t)(leftToOpaque ? LV_OPA_TRANSP : LV_OPA_COVER), 0);
        return f;
    };
    gearFadeL_ = makeFade(0, true);
    gearFadeR_ = makeFade(kGearViewW - kGearFadeW, false);

    // ---- Motor-power gauge (same left area as the gear; hidden until gear fades) ----
    const int kMBarX = kGearViewX, kMBarY = 128, kMBarW = kGearViewW, kMBarH = 15;
    motorBar_ = lv_bar_create(scr);
    lv_obj_set_size(motorBar_, kMBarW, kMBarH);
    lv_obj_set_pos(motorBar_, kMBarX, kMBarY);
    lv_bar_set_mode(motorBar_, LV_BAR_MODE_RANGE);         // fill the segment [0, value]
    lv_bar_set_range(motorBar_, -kBarRegen, kBarPower);    // internal units (non-linear map)
    lv_obj_set_style_bg_opa(motorBar_, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_radius(motorBar_, 3, LV_PART_MAIN);
    lv_obj_set_style_radius(motorBar_, 3, LV_PART_INDICATOR);
    lv_bar_set_start_value(motorBar_, 0, LV_ANIM_OFF);
    lv_bar_set_value(motorBar_, 0, LV_ANIM_OFF);
    // 0 marker at the proportional zero (~24% from the left, not the centre)
    const int kMZeroX = kMBarX + (int)(kMBarW * kMotorZeroFrac);
    motorZero_ = lv_obj_create(scr);
    lv_obj_remove_style_all(motorZero_);
    lv_obj_set_size(motorZero_, 2, kMBarH + 6);
    lv_obj_set_pos(motorZero_, kMZeroX, kMBarY - 3);
    lv_obj_set_style_bg_opa(motorZero_, LV_OPA_COVER, 0);
    // kW number + unit (below the bar, centred on the bar centre)
    motorNum_ = lv_label_create(scr);
    lv_obj_add_style(motorNum_, &stMed, 0);
    lv_label_set_text(motorNum_, "0");
    motorUnit_ = lv_label_create(scr);
    lv_obj_add_style(motorUnit_, &stSmall, 0);
    lv_label_set_text(motorUnit_, "kW");
    lv_obj_set_hidden(motorBar_, true);  lv_obj_set_style_opa(motorBar_, LV_OPA_TRANSP, 0);
    lv_obj_set_hidden(motorZero_, true); lv_obj_set_style_opa(motorZero_, LV_OPA_TRANSP, 0);
    lv_obj_set_hidden(motorNum_, true);  lv_obj_set_style_opa(motorNum_, LV_OPA_TRANSP, 0);
    lv_obj_set_hidden(motorUnit_, true); lv_obj_set_style_opa(motorUnit_, LV_OPA_TRANSP, 0);

    // AP max set-speed (center-left, mirrors the speed-limit sign). Number in the
    // same bold font as the limit; "최대" in blue underneath. Shown only when AP active.
    apSpeedNum_ = lv_label_create(scr);
    lv_obj_add_style(apSpeedNum_, &stLimit, 0);
    lv_obj_set_style_text_color(apSpeedNum_, lv_color_white(), 0);
    lv_obj_set_width(apSpeedNum_, 120);
    lv_obj_set_style_text_align(apSpeedNum_, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(apSpeedNum_, 524 - 60, 104);
    lv_label_set_text(apSpeedNum_, "");

    apMaxLabel_ = lv_label_create(scr);
    lv_obj_add_style(apMaxLabel_, &stSmall, 0);
    lv_obj_set_style_text_font(apMaxLabel_, &pretendard_bold_29, 0);   // bolder "최대" (24 * 1.2)
    lv_obj_set_style_text_color(apMaxLabel_, Col(kBlue), 0);
    lv_obj_set_width(apMaxLabel_, 120);
    lv_obj_set_style_text_align(apMaxLabel_, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(apMaxLabel_, 524 - 60, 156);
    lv_label_set_text(apMaxLabel_, "");

    // Turn signals (center top corners). Arrows are 66px native and drawn 1:1
    // (no transform) so they stay sharp; positioned to keep the previous centre.
    blinkLeft_  = MakeIcon(scr, &telltale_turn_left,  475, 3);
    lv_obj_set_style_image_recolor(blinkLeft_,  Col(kGreen), 0);
    blinkRight_ = MakeIcon(scr, &telltale_turn_right, 897, 3);
    lv_obj_set_style_image_recolor(blinkRight_, Col(kGreen), 0);

    // ---- CENTER-RIGHT: road speed-limit sign (LVGL shapes) ----
    // red disc + thin white outer outline. Was 120/92 (1.3x for the enlarged
    // number); scaled back down 0.8x (96/69) per feedback that it looked too
    // big, re-centered on the same spot (898, 140).
    limitRing_ = lv_obj_create(scr);
    lv_obj_remove_style_all(limitRing_);
    lv_obj_set_size(limitRing_, 96, 96);
    lv_obj_set_pos(limitRing_, 850, (kScreenH - 96) / 2);
    lv_obj_set_style_radius(limitRing_, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(limitRing_, Col(kRed), 0);
    lv_obj_set_style_bg_opa(limitRing_, LV_OPA_COVER, 0);
    lv_obj_set_style_outline_width(limitRing_, 2, 0);            // thin white outer line
    lv_obj_set_style_outline_color(limitRing_, lv_color_white(), 0);
    lv_obj_set_style_outline_opa(limitRing_, LV_OPA_COVER, 0);
    lv_obj_set_style_outline_pad(limitRing_, 1, 0);
    // white inner disc (leaves a thick red ring)
    limitInner_ = lv_obj_create(limitRing_);
    lv_obj_remove_style_all(limitInner_);
    lv_obj_set_size(limitInner_, 69, 69);
    lv_obj_set_style_radius(limitInner_, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(limitInner_, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(limitInner_, LV_OPA_COVER, 0);
    lv_obj_center(limitInner_);
    // number — bold, larger
    limitLabel_ = lv_label_create(limitInner_);
    lv_obj_add_style(limitLabel_, &stLimit, 0);
    lv_obj_set_style_text_color(limitLabel_, lv_color_black(), 0);
    lv_label_set_text(limitLabel_, "");
    lv_obj_center(limitLabel_);
    lv_obj_set_hidden(limitRing_, true);

    // ---- LEFT: 5x2 telltale grid (fixed positions) ----
    // col1 (lighting): low beam / high beam / position lamp / front fog / rear fog
    ttLowBeam_  = MakeIcon(scr, &telltale_beam_low,      kGridX0, kGridY[0]);
    ttHighBeam_ = MakeIcon(scr, &telltale_beam_high,     kGridX0, kGridY[1]);
    ttPosLamp_  = MakeIcon(scr, &telltale_position_lamp, kGridX0, kGridY[2]);
    ttFogFront_ = MakeIcon(scr, &telltale_fog_front,     kGridX0, kGridY[3]);
    ttFogRear_  = MakeIcon(scr, &telltale_fog_rear,      kGridX0, kGridY[4]);
    // col2 (warning): brake / abs / esc / traction off / EPB
    ttBrake_ = MakeIcon(scr, &telltale_brake,         kGridX1, kGridY[0]);
    ttAbs_   = MakeIcon(scr, &telltale_abs,           kGridX1, kGridY[1]);
    ttEsc_   = MakeIcon(scr, &telltale_esc,           kGridX1, kGridY[2]);
    ttTc_    = MakeIcon(scr, &telltale_traction_off,  kGridX1, kGridY[3]);
    ttPark_  = MakeIcon(scr, &telltale_park_fault,    kGridX1, kGridY[4]);   // fault only

    // ---- CENTER-BOTTOM: safety icons (6, centered on screen center) ----
    // park brake ON / seatbelt / door / hold / regen limited / TPMS
    const int sfStep = 54, sfY = 224;
    const int sfX0 = kCenterX - 2 * sfStep - 24 - sfStep / 2;  // center the 6-wide row
    // Ordered so the most-frequently-lit telltales sit nearest the centre:
    // edges (rare) = regen / TPMS, centre (frequent) = seatbelt / door.
    sfRegen_  = MakeIcon(scr, &telltale_regen_limited, sfX0 + 0 * sfStep, sfY);  // rare
    sfHold_   = MakeIcon(scr, &telltale_vehicle_hold,  sfX0 + 1 * sfStep, sfY);
    sfBelt_   = MakeIcon(scr, &telltale_seatbelt,      sfX0 + 2 * sfStep, sfY);  // frequent
    sfDoor_   = MakeIcon(scr, &telltale_door_open,     sfX0 + 3 * sfStep, sfY);  // frequent
    sfParkOn_ = MakeIcon(scr, &telltale_park,          sfX0 + 4 * sfStep, sfY);
    sfTpms_   = MakeIcon(scr, &telltale_tpms,          sfX0 + 5 * sfStep, sfY);  // rare

    // ---- RIGHT: range / battery / SOC ----
    // Range number + unit. Number is centred on the battery-bar centre each frame
    // (see Update); unit is baseline-aligned to the right of the number.
    rangeNumLabel_ = lv_label_create(scr);
    lv_obj_add_style(rangeNumLabel_, &stBig, 0);   // auto-width (shrinks to text)
    lv_label_set_text(rangeNumLabel_, "--");

    rangeUnitLabel_ = lv_label_create(scr);
    lv_obj_add_style(rangeUnitLabel_, &stSmall, 0);
    lv_label_set_text(rangeUnitLabel_, "KM");

    // Bar vertically centred on the screen (y=140); range above, E/F + SOC below.
    const int kBarX = 1010, kBarY = 132, kBarW = 354, kBarH = 15;
    batteryBar_ = lv_bar_create(scr);
    lv_obj_set_size(batteryBar_, kBarW, kBarH);
    lv_obj_set_pos(batteryBar_, kBarX, kBarY);
    lv_bar_set_range(batteryBar_, 0, 100);
    lv_obj_set_style_bg_color(batteryBar_, Col(0x555555), LV_PART_MAIN);       // empty = grey
    lv_obj_set_style_bg_opa(batteryBar_, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_bg_color(batteryBar_, lv_color_white(), LV_PART_INDICATOR); // full = white
    lv_obj_set_style_radius(batteryBar_, 3, LV_PART_MAIN);
    lv_obj_set_style_radius(batteryBar_, 3, LV_PART_INDICATOR);
    lv_bar_set_value(batteryBar_, 0, LV_ANIM_OFF);
    // 20% dividers (4 vertical lines cutting the bar into fifths)
    for (int i = 1; i <= 4; ++i) {
        lv_obj_t* div = lv_obj_create(scr);
        lv_obj_remove_style_all(div);
        lv_obj_set_size(div, 2, kBarH);
        lv_obj_set_pos(div, kBarX + (kBarW * i) / 5, kBarY);
        lv_obj_set_style_bg_opa(div, LV_OPA_COVER, 0);
        batDiv_[i - 1] = div;   // colour set by ApplyTheme (matches bg)
    }
    // E / F labels under the bar ends
    lv_obj_t* eLbl = lv_label_create(scr);
    lv_obj_add_style(eLbl, &stSmall, 0);
    lv_obj_set_pos(eLbl, kBarX, kBarY + kBarH + 2);
    lv_label_set_text(eLbl, "E");
    lv_obj_t* fLbl = lv_label_create(scr);
    lv_obj_add_style(fLbl, &stSmall, 0);
    lv_obj_set_pos(fLbl, kBarX + kBarW - 12, kBarY + kBarH + 2);
    lv_label_set_text(fLbl, "F");

    // SOC number centred on the bar centre, "%" baseline-aligned beside it.
    socNum_ = lv_label_create(scr);
    lv_obj_add_style(socNum_, &stMed, 0);
    lv_label_set_text(socNum_, "--");
    socUnit_ = lv_label_create(scr);
    lv_obj_add_style(socUnit_, &stSmall, 0);
    lv_label_set_text(socUnit_, "%");

    // ---- Side-approach warning gradients (top z-order, full height) ----
    auto makeEdge = [&](bool left) {
        lv_obj_t* e = lv_obj_create(scr);
        lv_obj_remove_style_all(e);
        lv_obj_set_size(e, 300, kScreenH);
        lv_obj_set_pos(e, left ? 0 : kScreenW - 300, 0);
        lv_obj_set_style_bg_opa(e, LV_OPA_COVER, 0);   // enable the bg fill (0 by default after remove_style_all)
        lv_obj_set_style_bg_color(e, Col(kRed), 0);
        lv_obj_set_style_bg_grad_color(e, Col(kRed), 0);
        lv_obj_set_style_bg_grad_dir(e, LV_GRAD_DIR_HOR, 0);
        // opaque at the screen edge, transparent toward centre
        lv_obj_set_style_bg_main_opa(e, (lv_opa_t)(left ? LV_OPA_COVER : LV_OPA_TRANSP), 0);
        lv_obj_set_style_bg_grad_opa(e, (lv_opa_t)(left ? LV_OPA_TRANSP : LV_OPA_COVER), 0);
        lv_obj_set_hidden(e, true);
        return e;
    };
    warnLeft_  = makeEdge(true);
    warnRight_ = makeEdge(false);

    ApplyTheme(false);   // dark by default until UI_isSunUp says otherwise
}

// ---------------------------------------------------------------------------
// Theme — retint bg / neutral text / gear / battery (semantic colours stay)
// ---------------------------------------------------------------------------

void ClusterScreen::ApplyTheme(bool day) {
    const ClusterTheme& t = day ? kWhite : kDark;
    g_theme = &t;

    lv_style_set_text_color(g_stSpeed, Col(t.textMain));
    lv_style_set_text_color(g_stBig,   Col(t.textMain));
    lv_style_set_text_color(g_stMed,   Col(t.textMain));
    lv_style_set_text_color(g_stSmall, Col(t.textDim));
    lv_style_set_text_color(g_stGear,  Col(t.gearDim));
    lv_obj_report_style_change(nullptr);

    lv_obj_set_style_bg_color(scr_, Col(t.bg), LV_PART_MAIN);
    lv_obj_set_style_bg_color(batteryBar_, Col(t.batEmpty), LV_PART_MAIN);
    lv_obj_set_style_bg_color(batteryBar_, Col(t.batFull),  LV_PART_INDICATOR);
    for (int i = 0; i < 4; ++i)
        if (batDiv_[i]) lv_obj_set_style_bg_color(batDiv_[i], Col(t.bg), 0);  // dividers = bg
    // motor gauge track + zero marker follow the theme (indicator colour set per-frame)
    if (motorBar_)  lv_obj_set_style_bg_color(motorBar_, Col(t.batEmpty), LV_PART_MAIN);
    if (motorZero_) lv_obj_set_style_bg_color(motorZero_, Col(t.textDim), 0);
    lv_obj_set_style_text_color(apSpeedNum_, Col(t.textMain), 0);
    // gear-carousel edge fades blend into the (theme) background
    lv_obj_set_style_bg_color(gearFadeL_, Col(t.bg), 0);
    lv_obj_set_style_bg_color(gearFadeR_, Col(t.bg), 0);
    lv_obj_set_style_bg_grad_color(gearFadeL_, Col(t.bg), 0);
    lv_obj_set_style_bg_grad_color(gearFadeR_, Col(t.bg), 0);
    // re-tint the currently shown gear item
    if (lastGearIdx_ >= 0) {
        for (int i = 0; i < 4; ++i) {
            lv_obj_set_style_text_color(gearItems_[i],
                Col(i == lastGearIdx_ ? t.gearActive : t.gearDim), 0);
        }
    }
    lastTheme_ = day ? 1 : 0;
}

// ---------------------------------------------------------------------------
// Update
// ---------------------------------------------------------------------------

void ClusterScreen::Update(const VehicleState& s) {
    char buf[64];

    // --- Theme (white in daylight, dark otherwise / when unknown) ---
    int wantTheme = (s.daylightValid && s.daylight) ? 1 : 0;
    if (wantTheme != lastTheme_) ApplyTheme(wantTheme == 1);

    uint32_t now = NowMs();

    // --- Speed (screen-centred group, fixed-width per digit) ---
    if (s.speedValid) {
        int v = static_cast<int>(s.speed + 0.5f);
        if (v < 0) v = 0;
        if (v > 999) v = 999;
        const int kSpeedColW = MaxDigitAdvance(&pretendard_bold_114);
        const int d0 = v / 100, d1 = (v / 10) % 10, d2 = v % 10;
        const int digits[3] = {d0, d1, d2};
        const int count = (v >= 100) ? 3 : (v >= 10 ? 2 : 1);
        const int startIdx = 3 - count;
        const int groupStartX = (3 - count) * kSpeedColW / 2;
        for (int i = 0; i < 3; ++i) {
            if (i < count) {
                snprintf(buf, sizeof(buf), "%d", digits[startIdx + i]);
                lv_label_set_text(speedDigit_[i], buf);
                lv_obj_set_hidden(speedDigit_[i], false);
                lv_obj_align(speedDigit_[i], LV_ALIGN_LEFT_MID, groupStartX + i * kSpeedColW, 0);
            } else {
                lv_obj_set_hidden(speedDigit_[i], true);
            }
        }
        lv_obj_set_hidden(speedRow_, false);
        lv_obj_set_hidden(speedDash_, true);
        lv_label_set_text(unitLabel_, UnitStr(s.speedUnit));
    } else {
        lv_obj_set_hidden(speedRow_, true);
        lv_obj_set_hidden(speedDash_, false);
        lv_label_set_text(unitLabel_, "");
    }

    // --- Gear gallery (carousel; size/weight/position animate together) ---
    if (s.gearValid) {
        int idx = static_cast<int>(s.gear);   // Park=0,R=1,N=2,D=3
        if (idx != lastGearIdx_) {
            // New current → bold + white; old current → regular + dim.
            lv_obj_set_style_text_font(gearItems_[idx], &pretendard_bold_48, 0);
            lv_obj_set_style_text_color(gearItems_[idx], Col(g_theme->gearActive), 0);
            if (lastGearIdx_ >= 0) {
                lv_obj_set_style_text_font(gearItems_[lastGearIdx_], &pretendard_28, 0);
                lv_obj_set_style_text_color(gearItems_[lastGearIdx_], Col(g_theme->gearDim), 0);
            }
            if (lastGearIdx_ < 0) {
                lv_obj_set_x(gearRow_, GearRowTargetX(idx));   // first show, no animation
            } else {
                StartAnim(gearRow_, GearAnimX, lv_obj_get_x(gearRow_), GearRowTargetX(idx));
                // Mask the font-size pop: start the incoming at the outgoing visual
                // size (~28/48) and grow to full; start the outgoing at its old size
                // (~48/28) and shrink. Set the start value now to avoid a 1-frame pop.
                GearAnimScale(gearItems_[idx], 149);
                StartAnim(gearItems_[idx], GearAnimScale, 149, LV_SCALE_NONE);
                GearAnimScale(gearItems_[lastGearIdx_], 439);
                StartAnim(gearItems_[lastGearIdx_], GearAnimScale, 439, LV_SCALE_NONE);
            }
            lastGearChangeMs_ = now;
            lastGearIdx_ = idx;
        }
        // P/N stay shown; D/R fade out ~2s after the change. Gear <-> motor cross-fade.
        bool wantGear = (idx == 0 || idx == 2) || (now - lastGearChangeMs_ < kGearHoldMs);
        if (wantGear != gearShown_) {
            StartAnim(gearView_, GearAnimOpa, lv_obj_get_style_opa(gearView_, LV_PART_MAIN),
                      wantGear ? LV_OPA_COVER : LV_OPA_TRANSP);
            for (lv_obj_t* o : {motorBar_, motorZero_, motorNum_, motorUnit_}) {
                lv_obj_set_hidden(o, false);   // keep drawable during the fade
                StartAnim(o, GearAnimOpa, lv_obj_get_style_opa(o, LV_PART_MAIN),
                          wantGear ? LV_OPA_TRANSP : LV_OPA_COVER);
            }
            gearShown_ = wantGear;
        }
    }

    // Motor-power gauge value (visible only when the gear is faded out).
    if (s.motorPowerValid) {
        int kw = static_cast<int>(s.motorPowerKw);
        int v = MotorBarValue(s.motorPowerKw);   // non-linear internal value
        lv_bar_set_start_value(motorBar_, v < 0 ? v : 0, LV_ANIM_OFF);  // fill [0, v]
        lv_bar_set_value(motorBar_, v < 0 ? 0 : v, LV_ANIM_OFF);
        lv_obj_set_style_bg_color(motorBar_, Col(kw >= 0 ? kGreen : kBlue), LV_PART_INDICATOR);
        snprintf(buf, sizeof(buf), "%d", kw);   // label shows real kW
        lv_label_set_text(motorNum_, buf);
    }
    lv_obj_update_layout(motorNum_);
    lv_obj_set_pos(motorNum_, (kGearViewX + kGearViewW / 2) - lv_obj_get_width(motorNum_) / 2, 150);
    lv_obj_align_to(motorUnit_, motorNum_, LV_ALIGN_OUT_RIGHT_MID, 4,
                    DigitCenterOffset(&pretendard_20) - DigitCenterOffset(&pretendard_36));

    // --- AP max set-speed (center-left, only when AP engaged) ---
    if (s.apValid && s.setSpeedValid &&
        (s.apState == ApState::ActiveNominal || s.apState == ApState::ActiveRestricted ||
         s.apState == ApState::ActiveNavigate)) {
        snprintf(buf, sizeof(buf), "%d", static_cast<int>(s.setSpeed + 0.5f));
        lv_label_set_text(apSpeedNum_, buf);
        lv_label_set_text(apMaxLabel_, "\xEC\xB5\x9C\xEB\x8C\x80");  // "최대" (UTF-8)
    } else {
        lv_label_set_text(apSpeedNum_, "");
        lv_label_set_text(apMaxLabel_, "");
    }

    // --- Road speed limit sign ---
    if (s.speedLimitValid) {
        snprintf(buf, sizeof(buf), "%d", s.speedLimit);
        bool threeDigit = strlen(buf) >= 3;
        // 3-digit limits (100/110/120) get a smaller font so they don't
        // crowd the sign; 2-digit limits keep the original, larger size.
        const lv_font_t* lf = threeDigit ? &pretendard_bold_37 : &pretendard_bold_47;
        lv_obj_set_style_text_font(limitLabel_, lf, 0);
        lv_label_set_text(limitLabel_, buf);
        // Centre the digit ink itself (font-metric based) — works for both fonts.
        lv_obj_align(limitLabel_, LV_ALIGN_CENTER, 0, DigitCenterOffset(lf));
        // Overspeed (no direct CAN flag) → flash the sign. Solid when within limit.
        bool overspeed = s.speedValid && s.speed > s.speedLimit + 5;
        bool phase = limitBlink_.Tick(overspeed, now, kBlinkIntervalMs);
        lv_obj_set_hidden(limitRing_, overspeed && !phase);
    } else {
        limitBlink_.Tick(false, now, kBlinkIntervalMs);
        lv_obj_set_hidden(limitRing_, true);
    }

    // --- Side-approach warning: red edge gradient ---
    // Enter/exit: the strip slides out from the screen edge (width 0→full) and
    // fades in over ~220ms; reverses on exit. L1 = static thin 15px bottom strip;
    // L2 = full height, stronger, width breathes 160–200px (~0.9s, 2/3 of prior 240–300).
    auto edge = [&](lv_obj_t* o, EdgeAnim& st, BlindSpotWarn w, bool left) {
        bool want = (w != BlindSpotWarn::None);
        if (want != st.shown) { st.shown = want; st.animMs = now; }
        if (want) st.level = w;                        // remember level while shown
        float t = (now - st.animMs) / 220.0f; if (t > 1.0f) t = 1.0f;
        float e = t * t * (3.0f - 2.0f * t);           // smoothstep
        float env = want ? e : (1.0f - e);             // 0..1 enter / exit envelope
        if (env <= 0.01f) { lv_obj_set_hidden(o, true); return; }
        bool l2 = (st.level == BlindSpotWarn::Level2);
        int baseW = 300;
        if (l2) { float ph = 0.5f + 0.5f * sinf(k2Pi * (now % 900) / 900.0f); baseW = 160 + int(40 * ph); }
        int width  = int(baseW * env);                 // slides out from the edge
        int height = l2 ? kScreenH : 15;               // L1 = thin bottom strip
        lv_obj_set_size(o, width, height);
        lv_obj_set_pos(o, left ? 0 : kScreenW - width, l2 ? 0 : kScreenH - height);
        lv_obj_set_style_opa(o, (lv_opa_t)int((l2 ? 255 : 190) * env), 0);  // fade
        lv_obj_set_hidden(o, false);
    };
    edge(warnLeft_,  warnL_, s.blindSpotLeft,  true);
    edge(warnRight_, warnR_, s.blindSpotRight, false);

    // --- Left grid: col1 (lighting) ---
    SetTell(ttLowBeam_, s.lowBeam, kGreen);
    // high beam slot: manual high beam / auto-high-beam active (blue) / auto-high-beam standby (grey)
    if (s.highBeam && !s.autoHighBeam) {
        lv_image_set_src(ttHighBeam_, &telltale_beam_high);       SetTell(ttHighBeam_, true, kBlue);
    } else if (s.highBeam && s.autoHighBeam) {
        lv_image_set_src(ttHighBeam_, &telltale_beam_auto);       SetTell(ttHighBeam_, true, kBlue);
    } else if (s.autoHighBeam) {
        lv_image_set_src(ttHighBeam_, &telltale_beam_auto);       SetTell(ttHighBeam_, true, kGrey);
    } else {
        SetTell(ttHighBeam_, false, kBlue);
    }
    // Position lamp: light switch actively on (On/Parking) OR low beam on.
    // High beam alone no longer implies the position lamp.
    SetTell(ttPosLamp_, s.lightSwitch == LightSwitchMode::On ||
                         s.lightSwitch == LightSwitchMode::Parking ||
                         s.lowBeam, kGreen);
    SetTell(ttFogFront_, s.frontFogOn, kGreen);
    SetTell(ttFogRear_,  s.rearFogOn,  kAmber);

    // --- Left grid: col2 (warning) ---
    SetTell(ttBrake_, s.brakeFault, kRed);
    // ABS: solid amber = fault (priority); flashing green = actively braking (not a fault).
    // Own blink timer so it always starts on the instant absActive goes true.
    bool absPhase = absBlink_.Tick(!s.absFault && s.absActive, now, kBlinkIntervalMs);
    if (s.absFault) {
        SetTell(ttAbs_, true, kAmber);
    } else {
        SetTellBlink(ttAbs_, s.absActive, kGreen, /*blink=*/true, absPhase);
    }
    // ESC: solid amber = fault; flashing amber = actively controlling (not a fault).
    bool escPhase = escBlink_.Tick(!s.escFault && s.escActive, now, kBlinkIntervalMs);
    if (s.escFault) {
        SetTell(ttEsc_, true, kAmber);
    } else {
        SetTellBlink(ttEsc_, s.escActive, kAmber, /*blink=*/true, escPhase);
    }
    SetTell(ttTc_, s.tractionControlOff, kAmber);
    // Park brake: fault stays in the left grid; engaged now lives in center-bottom.
    SetTell(ttPark_, s.parkBrakeFault, kAmber);

    // --- Center-bottom safety ---
    SetTell(sfParkOn_, s.parkBrakeOn, kRed);
    SetTell(sfBelt_, s.driverBeltUnbuckled || s.passengerBeltUnbuckled, kRed);
    SetTell(sfDoor_, s.doorOpen, kRed);
    SetTell(sfHold_, s.vehicleHold, kHold);
    SetTell(sfRegen_, s.regenLimited, kGreen);
    // TPMS: solid = pressure warning (soft=amber/hard=red); flashing red = sensor/system fault.
    bool tpmsPhase = tpmsBlink_.Tick(s.tpmsFault, now, kBlinkIntervalMs);
    if (s.tpmsFault) {
        SetTellBlink(sfTpms_, true, kRed, /*blink=*/true, tpmsPhase);
    } else if (s.tpmsHard) {
        SetTell(sfTpms_, true, kRed);
    } else if (s.tpmsSoft) {
        SetTell(sfTpms_, true, kAmber);
    } else {
        SetTell(sfTpms_, false, kRed);
    }

    // --- Right: range (unit follows speed; mi→km applied only for km) ---
    bool useMi = (s.speedUnit == SpeedUnit::Mph);
    lv_label_set_text(rangeUnitLabel_, useMi ? "MI" : "KM");
    if (s.rangeValid) {
        float r = useMi ? s.rangeMi : s.rangeKm;   // rangeKm already converted in builder
        snprintf(buf, sizeof(buf), "%d", static_cast<int>(r + 0.5f));
        lv_label_set_text(rangeNumLabel_, buf);
    } else {
        lv_label_set_text(rangeNumLabel_, "--");
    }
    // Centre the number on the battery-bar centre (x=1187); y=65 (moved down
    // 15px per feedback). The unit sits 5px above the number's box-bottom.
    lv_obj_update_layout(rangeNumLabel_);
    lv_obj_set_pos(rangeNumLabel_, 1187 - lv_obj_get_width(rangeNumLabel_) / 2, 65);
    // Vertically centre the unit on the number's digit (metric-aware so it tracks
    // the number's ink centre, not its descender-padded box).
    lv_obj_align_to(rangeUnitLabel_, rangeNumLabel_, LV_ALIGN_OUT_RIGHT_MID, 6,
                    DigitCenterOffset(&pretendard_20) - DigitCenterOffset(&pretendard_62));
    if (s.batterySocValid) {
        lv_bar_set_value(batteryBar_, s.batterySoc, LV_ANIM_OFF);
        snprintf(buf, sizeof(buf), "%d", s.batterySoc);
        lv_label_set_text(socNum_, buf);
    } else {
        lv_bar_set_value(batteryBar_, 0, LV_ANIM_OFF);
        lv_label_set_text(socNum_, "--");
    }
    // Centre the SOC number on the bar centre (x=1187); "%" vertically centred on it.
    lv_obj_update_layout(socNum_);
    lv_obj_set_pos(socNum_, 1187 - lv_obj_get_width(socNum_) / 2, 169);
    lv_obj_align_to(socUnit_, socNum_, LV_ALIGN_OUT_RIGHT_MID, 4,
                    DigitCenterOffset(&pretendard_20) - DigitCenterOffset(&pretendard_36));

    // --- Turn signals / hazard — one shared timer so left/right/hazard always
    // blink in perfect sync, but it only starts (in the ON phase) the moment
    // any of them actually turns on.
    bool turnPhase = turnSignalBlink_.Tick(s.leftBlink || s.rightBlink || s.hazard, now, kBlinkIntervalMs);
    lv_obj_set_hidden(blinkLeft_,  !((s.leftBlink  || s.hazard) && turnPhase));
    lv_obj_set_hidden(blinkRight_, !((s.rightBlink || s.hazard) && turnPhase));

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
