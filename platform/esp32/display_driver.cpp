#include "display_driver.h"

bool DisplayDriverInit(const DisplayDriverConfig& cfg)
{
    (void)cfg;
    // V2: esp_lcd MIPI DSI init for TXW700066S0-CTP
    return true;
}

void DisplayDriverDeinit()
{
    // V2: tear down MIPI panel
}
