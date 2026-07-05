#pragma once

// MIPI DSI panel driver — V2 hardware integration (TXW700066S0-CTP).
// V1: stub only; LVGL uses an internal null flush callback.

struct DisplayDriverConfig {
    int width  = 1424;
    int height = 280;
};

bool DisplayDriverInit(const DisplayDriverConfig& cfg);
void DisplayDriverDeinit();
