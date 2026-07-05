#include "decode_task_launcher.h"
#include "../../src/core/decode_task.h"
#include "../../src/can/can_queue.h"
#include "../../src/can/can_frame.h"
#include "../../src/can/generated/signal_cache.h"

extern "C" {
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
}

#include <atomic>

namespace {

CanQueue<PtFrame, 128> g_ptQueue;
CanQueue<VhFrame, 256> g_vhQueue;
SignalCache            g_cache;
std::atomic<bool>      g_running{true};
TaskHandle_t           g_taskHandle = nullptr;

void DecodeTaskEntry(void*)
{
    DecodeTaskRun(g_ptQueue, g_vhQueue, g_cache, g_running);
    g_taskHandle = nullptr;
    vTaskDelete(nullptr);
}

} // namespace

void StartDecodeTask()
{
    if (g_taskHandle != nullptr) {
        return;
    }
    g_running.store(true, std::memory_order_relaxed);
    xTaskCreatePinnedToCore(
        DecodeTaskEntry,
        "decode",
        12288,
        nullptr,
        10,
        &g_taskHandle,
        0);
}

void StopDecodeTask()
{
    g_running.store(false, std::memory_order_relaxed);
    while (g_taskHandle != nullptr) {
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
