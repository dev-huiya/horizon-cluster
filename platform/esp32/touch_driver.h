#pragma once

struct TouchPoint {
    int  x     = 0;
    int  y     = 0;
    bool pressed = false;
};

bool TouchDriverInit();
void TouchDriverDeinit();
bool TouchDriverRead(TouchPoint& out);
