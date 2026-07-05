#include "lvgl_task.h"
#include "display_driver.h"
#include "touch_driver.h"
#include "../../src/ui/cluster_screen.h"
#include "../../src/vehicle/vehicle_state_service.h"

extern "C" {
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
}

#include "lvgl.h"

namespace {

constexpr int kDisplayW = 1424;
constexpr int kDisplayH = 280;

TaskHandle_t g_taskHandle = nullptr;

void FlushStub(lv_display_t* disp, const lv_area_t* area, uint8_t* px_map)
{
    (void)area;
    (void)px_map;
    lv_display_flush_ready(disp);
}

void LvglTaskEntry(void*)
{
    DisplayDriverConfig dispCfg{};
    DisplayDriverInit(dispCfg);
    TouchDriverInit();

    lv_init();

    static lv_color_t buf1[kDisplayW * 10];
    lv_display_t* disp = lv_display_create(kDisplayW, kDisplayH);
    lv_display_set_flush_cb(disp, FlushStub);
    lv_display_set_buffers(
        disp,
        buf1,
        nullptr,
        sizeof(buf1),
        LV_DISPLAY_RENDER_MODE_PARTIAL);

    ClusterScreen screen;
    screen.Create();

    while (true) {
        TouchPoint tp{};
        TouchDriverRead(tp);
        (void)tp;

        screen.Update(VehicleStateService::Instance().GetState());
        lv_timer_handler();
        vTaskDelay(pdMS_TO_TICKS(16));
    }
}

} // namespace

void StartLvglTask()
{
    if (g_taskHandle != nullptr) {
        return;
    }
    xTaskCreatePinnedToCore(
        LvglTaskEntry,
        "lvgl",
        24576,
        nullptr,
        8,
        &g_taskHandle,
        1);
}

void StopLvglTask()
{
    if (g_taskHandle != nullptr) {
        vTaskDelete(g_taskHandle);
        g_taskHandle = nullptr;
    }
    TouchDriverDeinit();
    DisplayDriverDeinit();
}
