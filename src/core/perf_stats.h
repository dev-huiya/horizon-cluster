#pragma once
#include <cstdint>

// ---------------------------------------------------------------------------
// Per-frame performance counters populated by DecodeTask and LvglTask.
// Read by ImGui Signal Monitor (Windows only).
// All times in microseconds.
// ---------------------------------------------------------------------------

struct PerfStats {
    uint32_t snapshot_us = 0;   // SignalCache memcpy duration
    uint32_t decode_us   = 0;   // total decode time this frame (PT + VH)
    uint32_t builder_us  = 0;   // VehicleStateBuilder::Build()
    uint32_t swap_us     = 0;   // double buffer Swap()
    uint32_t lvgl_us     = 0;   // lv_timer_handler() + flush
    uint32_t frame_ms    = 0;   // wall-clock time of last completed frame
};
