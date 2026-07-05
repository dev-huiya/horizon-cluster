#pragma once

// TWAI (CAN) driver — V2 hardware integration.
// V1: stub only; firmware compiles without a transceiver connected.

struct TwaiDriverConfig {
    int pt_tx_gpio = -1;
    int pt_rx_gpio = -1;
    int vh_tx_gpio = -1;
    int vh_rx_gpio = -1;
};

bool TwaiDriverInit(const TwaiDriverConfig& cfg);
void TwaiDriverDeinit();
