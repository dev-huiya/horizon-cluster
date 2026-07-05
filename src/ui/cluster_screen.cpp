#include "cluster_screen.h"
#include "formatters.h"
#include <cstdio>
#include <cstring>
// fprintf for per-frame debug output
#include <cstdlib>

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

static uint32_t NowMs() {
    return lv_tick_get();
}

// ---------------------------------------------------------------------------
// Create — build the static widget tree once.
// Layout: 1424 × 280 landscape strip (dark background).
//
//  | ◀          [speed] km/h        ▶  |  D   AP:ON   |  Limit:80  |
//  |                                   |              |  Light:AUTO |
// ---------------------------------------------------------------------------

void ClusterScreen::Create(lv_obj_t* parent) {
    lv_obj_t* scr = parent ? parent : lv_scr_act();
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x111111), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, LV_PART_MAIN);

    static lv_style_t styleLarge;
    lv_style_init(&styleLarge);
    lv_style_set_text_color(&styleLarge, lv_color_white());
    lv_style_set_text_font(&styleLarge, &lv_font_montserrat_48);

    static lv_style_t styleMed;
    lv_style_init(&styleMed);
    lv_style_set_text_color(&styleMed, lv_color_white());
    lv_style_set_text_font(&styleMed, &lv_font_montserrat_28);

    static lv_style_t styleSmall;
    lv_style_init(&styleSmall);
    lv_style_set_text_color(&styleSmall, lv_color_hex(0xAAAAAA));
    lv_style_set_text_font(&styleSmall, &lv_font_montserrat_20);

    // --- Left blinker ---
    leftBlinkLabel_ = lv_label_create(scr);
    lv_obj_add_style(leftBlinkLabel_, &styleLarge, 0);
    lv_obj_set_pos(leftBlinkLabel_, 20, 90);
    lv_label_set_text(leftBlinkLabel_, " ");

    // --- Speed ---
    speedLabel_ = lv_label_create(scr);
    lv_obj_add_style(speedLabel_, &styleLarge, 0);
    lv_obj_set_pos(speedLabel_, 550, 60);
    lv_label_set_text(speedLabel_, "--");

    // --- Unit ---
    unitLabel_ = lv_label_create(scr);
    lv_obj_add_style(unitLabel_, &styleSmall, 0);
    lv_obj_set_pos(unitLabel_, 660, 110);
    lv_label_set_text(unitLabel_, "");

    // --- Right blinker ---
    rightBlinkLabel_ = lv_label_create(scr);
    lv_obj_add_style(rightBlinkLabel_, &styleLarge, 0);
    lv_obj_set_pos(rightBlinkLabel_, 820, 90);
    lv_label_set_text(rightBlinkLabel_, " ");

    // --- Gear ---
    gearLabel_ = lv_label_create(scr);
    lv_obj_add_style(gearLabel_, &styleLarge, 0);
    lv_obj_set_pos(gearLabel_, 950, 80);
    lv_label_set_text(gearLabel_, "--");

    // --- AP ---
    apLabel_ = lv_label_create(scr);
    lv_obj_add_style(apLabel_, &styleMed, 0);
    lv_obj_set_pos(apLabel_, 1050, 90);
    lv_label_set_text(apLabel_, "AP: --");

    // --- Speed limit ---
    limitLabel_ = lv_label_create(scr);
    lv_obj_add_style(limitLabel_, &styleMed, 0);
    lv_obj_set_pos(limitLabel_, 1250, 60);
    lv_label_set_text(limitLabel_, "");

    // --- Lights ---
    lightLabel_ = lv_label_create(scr);
    lv_obj_add_style(lightLabel_, &styleSmall, 0);
    lv_obj_set_pos(lightLabel_, 1230, 100);
    lv_label_set_text(lightLabel_, "");

    // --- Debug overlay (bottom-left) ---
    static lv_style_t styleDbg;
    lv_style_init(&styleDbg);
    lv_style_set_text_color(&styleDbg, lv_color_hex(0xFFFF00));
    lv_style_set_text_font(&styleDbg, &lv_font_montserrat_20);
    dbgLabel_ = lv_label_create(scr);
    lv_obj_add_style(dbgLabel_, &styleDbg, 0);
    lv_obj_set_pos(dbgLabel_, 4, 248);
    lv_label_set_text(dbgLabel_, "DBG:init");
}

// ---------------------------------------------------------------------------
// Update — called every frame by LvglTask.
// ---------------------------------------------------------------------------

void ClusterScreen::Update(const VehicleState& s) {
    char buf[64];

    // --- Speed ---
    if (s.speedValid) {
        snprintf(buf, sizeof(buf), "%.0f", s.speed);
        lv_label_set_text(speedLabel_, buf);
        lv_label_set_text(unitLabel_, UnitStr(s.speedUnit));
    } else {
        lv_label_set_text(speedLabel_, "--");
        lv_label_set_text(unitLabel_, "");
    }

    // --- Gear ---
    lv_label_set_text(gearLabel_, s.gearValid ? GearStr(s.gear) : "--");

    // --- AP ---
    lv_label_set_text(apLabel_, s.apValid ? ApStr(s.apState) : "AP: --");

    // --- Speed limit ---
    if (s.speedLimitValid) {
        snprintf(buf, sizeof(buf), "Lim %d", s.speedLimit);
        lv_label_set_text(limitLabel_, buf);
    } else {
        lv_label_set_text(limitLabel_, "");
    }

    // --- Lights ---
    {
        const char* sw   = LightSwitchStr(s.lightSwitch);
        const char* low  = s.lowBeam  ? " Lo" : "";
        const char* high = s.highBeam ? " Hi" : "";
        snprintf(buf, sizeof(buf), "%s%s%s", sw, low, high);
        lv_label_set_text(lightLabel_, buf);
    }

    // --- Blinkers (500ms toggle driven by lv_tick) ---
    uint32_t now = NowMs();
    if (now - lastBlinkMs_ >= kBlinkIntervalMs) {
        blinkPhase_  = !blinkPhase_;
        lastBlinkMs_ = now;
    }
    lv_label_set_text(leftBlinkLabel_,  (s.leftBlink  && blinkPhase_) ? "<" : " ");
    lv_label_set_text(rightBlinkLabel_, (s.rightBlink && blinkPhase_) ? ">" : " ");

    // --- Debug overlay ---
    ++dbgUpdateCount_;
    {
        char dbgBuf[64];
        snprintf(dbgBuf, sizeof(dbgBuf),
            "DBG#%u spd%s=%.0f gear%s=%d",
            dbgUpdateCount_,
            s.speedValid ? "+" : "-", s.speed,
            s.gearValid  ? "+" : "-", static_cast<int>(s.gear));
        lv_label_set_text(dbgLabel_, dbgBuf);
    }

    // Console log every 60 updates (~1 s)
    if (dbgUpdateCount_ % 60 == 1) {
        fprintf(stderr,
            "[CLUSTER update#%u] speedValid=%d speed=%.1f gearValid=%d gear=%d"
            " apValid=%d ptBus=%d vhBus=%d tick=%u\n",
            dbgUpdateCount_,
            s.speedValid, s.speed,
            s.gearValid,  static_cast<int>(s.gear),
            s.apValid,
            s.ptBusAlive, s.vhBusAlive,
            now);
        fflush(stderr);
    }
}
