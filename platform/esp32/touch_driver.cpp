#include "touch_driver.h"

bool TouchDriverInit()
{
    // V2: I2C touch controller for TXW700066S0-CTP
    return true;
}

void TouchDriverDeinit()
{
}

bool TouchDriverRead(TouchPoint& out)
{
    out.pressed = false;
    return true;
}
