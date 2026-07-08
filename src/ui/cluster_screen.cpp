#include "cluster_screen.h"
#include "formatters.h"
#include <cstdio>
#include <cstring>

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
    LV_FONT_DECLARE(pretendard_bold_30);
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

    // ---- CENTER: speed (absolute screen center, vertical + horizontal) ----
    speedLabel_ = lv_label_create(scr);
    lv_obj_add_style(speedLabel_, &stSpeed, 0);
    lv_obj_set_width(speedLabel_, 480);   // 320 * 1.5 (matches pretendard_bold_114)
    lv_obj_set_style_text_align(speedLabel_, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(speedLabel_, LV_ALIGN_CENTER, 0, 0);   // number at true screen centre
    lv_label_set_text(speedLabel_, "--");

    unitLabel_ = lv_label_create(scr);
    lv_obj_add_style(unitLabel_, &stSmall, 0);
    lv_obj_set_style_text_font(unitLabel_, &pretendard_24, 0);   // speed unit (20 * 1.2)
    lv_obj_set_width(unitLabel_, 192);    // 160 * 1.2
    lv_obj_set_style_text_align(unitLabel_, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(unitLabel_, LV_ALIGN_CENTER, 0, 50);   // just below the centred number (was overlapping at 40)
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
        lv_obj_set_style_bg_color(f, Col(0x111111), 0);
        lv_obj_set_style_bg_grad_dir(f, LV_GRAD_DIR_HOR, 0);
        lv_obj_set_style_bg_grad_color(f, Col(0x111111), 0);
        lv_obj_set_style_bg_main_opa(f, (lv_opa_t)(leftToOpaque ? LV_OPA_COVER : LV_OPA_TRANSP), 0);
        lv_obj_set_style_bg_grad_opa(f, (lv_opa_t)(leftToOpaque ? LV_OPA_TRANSP : LV_OPA_COVER), 0);
        return f;
    };
    gearFadeL_ = makeFade(0, true);
    gearFadeR_ = makeFade(kGearViewW - kGearFadeW, false);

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
    lv_obj_set_pos(apMaxLabel_, 524 - 60, 161);   // shifted down to clear the taller number above
    lv_label_set_text(apMaxLabel_, "");

    // Turn signals (center top corners, image arrows tinted green).
    // Scaled 1.5x via transform (icons themselves are not regenerated); pivot
    // set to center so the enlarged arrow stays visually anchored in place.
    blinkLeft_  = MakeIcon(scr, &telltale_turn_left,  486, 14);
    lv_obj_set_style_image_recolor(blinkLeft_,  Col(kGreen), 0);
    lv_obj_set_style_transform_pivot_x(blinkLeft_, LV_PCT(50), 0);
    lv_obj_set_style_transform_pivot_y(blinkLeft_, LV_PCT(50), 0);
    lv_obj_set_style_transform_scale_x(blinkLeft_, 384, 0);   // 256 * 1.5
    lv_obj_set_style_transform_scale_y(blinkLeft_, 384, 0);
    blinkRight_ = MakeIcon(scr, &telltale_turn_right, 908, 14);
    lv_obj_set_style_image_recolor(blinkRight_, Col(kGreen), 0);
    lv_obj_set_style_transform_pivot_x(blinkRight_, LV_PCT(50), 0);
    lv_obj_set_style_transform_pivot_y(blinkRight_, LV_PCT(50), 0);
    lv_obj_set_style_transform_scale_x(blinkRight_, 384, 0);  // 256 * 1.5
    lv_obj_set_style_transform_scale_y(blinkRight_, 384, 0);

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
    sfParkOn_ = MakeIcon(scr, &telltale_park,          sfX0 + 0 * sfStep, sfY);
    sfBelt_   = MakeIcon(scr, &telltale_seatbelt,      sfX0 + 1 * sfStep, sfY);
    sfDoor_   = MakeIcon(scr, &telltale_door_open,     sfX0 + 2 * sfStep, sfY);
    sfHold_   = MakeIcon(scr, &telltale_vehicle_hold,  sfX0 + 3 * sfStep, sfY);
    sfRegen_  = MakeIcon(scr, &telltale_regen_limited, sfX0 + 4 * sfStep, sfY);
    sfTpms_   = MakeIcon(scr, &telltale_tpms,          sfX0 + 5 * sfStep, sfY);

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

    // --- Speed (absolute-centered, max 3 digits) ---
    if (s.speedValid) {
        snprintf(buf, sizeof(buf), "%d", static_cast<int>(s.speed + 0.5f));
        lv_label_set_text(speedLabel_, buf);
        lv_label_set_text(unitLabel_, UnitStr(s.speedUnit));
    } else {
        lv_label_set_text(speedLabel_, "--");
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
            lastGearIdx_ = idx;
        }
    }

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
        lv_obj_set_style_text_font(limitLabel_, threeDigit ? &pretendard_bold_30 : &pretendard_bold_47, 0);
        lv_label_set_text(limitLabel_, buf);
        // Re-center, nudged up by base_line/2 (47pt:10/2=5, 30pt:6/2=3) so the
        // digit ink — which has no descender — looks vertically centered
        // instead of the font's descender-padded box.
        lv_obj_align(limitLabel_, LV_ALIGN_CENTER, 0, threeDigit ? -3 : -5);
        lv_obj_set_hidden(limitRing_, false);
    } else {
        lv_obj_set_hidden(limitRing_, true);
    }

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
    // Baseline-align the unit to the number's glyph baseline (not the raw label
    // box, which reserves extra descender space the digits never use):
    // pretendard_62 base_line=14, pretendard_20 base_line=4 -> yofs = 4-14 = -10.
    lv_obj_align_to(rangeUnitLabel_, rangeNumLabel_, LV_ALIGN_OUT_RIGHT_BOTTOM, 6, -10);
    if (s.batterySocValid) {
        lv_bar_set_value(batteryBar_, s.batterySoc, LV_ANIM_OFF);
        snprintf(buf, sizeof(buf), "%d", s.batterySoc);
        lv_label_set_text(socNum_, buf);
    } else {
        lv_bar_set_value(batteryBar_, 0, LV_ANIM_OFF);
        lv_label_set_text(socNum_, "--");
    }
    // Centre the SOC number on the bar centre (x=1187); "%" baseline-aligned beside.
    lv_obj_update_layout(socNum_);
    lv_obj_set_pos(socNum_, 1187 - lv_obj_get_width(socNum_) / 2, 169);
    // Baseline-align: pretendard_36 base_line=7, pretendard_20 base_line=4 -> yofs = 4-7 = -3.
    lv_obj_align_to(socUnit_, socNum_, LV_ALIGN_OUT_RIGHT_BOTTOM, 4, -3);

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
