#include "vehicle_state_service.h"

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
}

void VehicleStateService::CommitSnapshot(const SignalCacheSnapshot& snap) {
    lastSnap_ = snap;
}

PerfStats& VehicleStateService::MutableStats() {
    return stats_;
}
