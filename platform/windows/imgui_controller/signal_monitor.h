#pragma once

// ---------------------------------------------------------------------------
// SignalMonitor — ImGui window displaying the last SignalCacheSnapshot.
// This shows the exact data that VehicleStateBuilder received, making it
// easy to verify the full decode → build → UI pipeline.
// ---------------------------------------------------------------------------

class SignalMonitor {
public:
    void Draw();
};
