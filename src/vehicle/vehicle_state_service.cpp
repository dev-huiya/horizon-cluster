#include "vehicle_state_service.h"
#include <cstdio>
#include <cstdint>

VehicleStateService& VehicleStateService::Instance() {
    static VehicleStateService instance;
    return instance;
}

const VehicleState& VehicleStateService::GetState() const {
    return buffers_[front_.load(std::memory_order_acquire)];
}

const SignalCacheSnapshot& VehicleStateService::LastSnapshot() const {
    return lastSnap_;
}

const PerfStats& VehicleStateService::Stats() const {
    return stats_;
}

VehicleState& VehicleStateService::BackBuffer() {
    int back = 1 - front_.load(std::memory_order_relaxed);
    return buffers_[back];
}

void VehicleStateService::Swap() {
    int back = 1 - front_.load(std::memory_order_relaxed);
    front_.store(back, std::memory_order_release);

    static uint32_t swapCount = 0;
    ++swapCount;
    if (swapCount % 60 == 1) {
        const VehicleState& s = buffers_[back];
        fprintf(stderr,
            "[SERVICE swap#%u] front=%d speedValid=%d speed=%.1f gearValid=%d gear=%d\n",
            swapCount, back, s.speedValid, s.speed, s.gearValid, (int)s.gear);
        fflush(stderr);
    }
}

void VehicleStateService::CommitSnapshot(const SignalCacheSnapshot& snap) {
    lastSnap_ = snap;
}

PerfStats& VehicleStateService::MutableStats() {
    return stats_;
}
