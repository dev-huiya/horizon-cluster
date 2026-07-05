#pragma once
#include <cstddef>
#include <mutex>

// Lock-based circular FIFO with drop-oldest overflow policy.
// On ESP32 (V2) this will be replaced with FreeRTOS QueueHandle_t.
// Write: CanSourceTask / CanRxTask  (producer)
// Read:  DecodeTask                 (consumer)
template<typename T, size_t N>
class CanQueue {
public:
    void pushDropOldest(const T& frame) {
        std::lock_guard<std::mutex> lk(mutex_);
        if (count_ == N) {
            // Drop oldest to make room
            head_ = (head_ + 1) % N;
            --count_;
        }
        buf_[tail_] = frame;
        tail_ = (tail_ + 1) % N;
        ++count_;
    }

    bool pop(T& out) {
        std::lock_guard<std::mutex> lk(mutex_);
        if (count_ == 0) return false;
        out  = buf_[head_];
        head_ = (head_ + 1) % N;
        --count_;
        return true;
    }

    bool empty() const {
        std::lock_guard<std::mutex> lk(mutex_);
        return count_ == 0;
    }

    size_t size() const {
        std::lock_guard<std::mutex> lk(mutex_);
        return count_;
    }

private:
    T      buf_[N];
    size_t head_  = 0;
    size_t tail_  = 0;
    size_t count_ = 0;
    mutable std::mutex mutex_;
};
