#pragma once
#include <cstdint>

enum class CanBus : uint8_t {
    PT = 0,
    VH = 1,
    CH = 2,
    BD = 3,
};

struct PtFrame {
    uint32_t id;
    uint8_t  dlc;
    uint8_t  data[8];
};

struct VhFrame {
    uint32_t id;
    uint8_t  dlc;
    uint8_t  data[8];
};

struct ChFrame {
    uint32_t id;
    uint8_t  dlc;
    uint8_t  data[8];
};

struct BdFrame {
    uint32_t id;
    uint8_t  dlc;
    uint8_t  data[8];
};
