/**
 * ESP32-P4 platform entry point.
 *
 * V1: compiles without hardware — stub TWAI / MIPI / touch drivers.
 * Shared decode + UI logic lives in src/ and is identical to Windows.
 */

extern "C" {
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
}

#include "twai_driver.h"
#include "decode_task_launcher.h"
#include "lvgl_task.h"
#include "../../src/vehicle/vehicle_state_service.h"

extern "C" void app_main(void)
{
    (void)VehicleStateService::Instance();

    TwaiDriverConfig twaiCfg{};
    TwaiDriverInit(twaiCfg);

    StartDecodeTask();
    StartLvglTask();

    while (true) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
