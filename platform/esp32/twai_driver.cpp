#include "twai_driver.h"

bool TwaiDriverInit(const TwaiDriverConfig& cfg)
{
    (void)cfg;
    // V2: install TWAI0 (VH) + TWAI1 (PT) and start CanRxTask
    return true;
}

void TwaiDriverDeinit()
{
    // V2: uninstall TWAI drivers
}
