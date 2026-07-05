/**
 * app_main.cpp — ESP32-P4 platform entry point (V2).
 *
 * V1 status: scaffold only — no hardware connected.
 * All hardware init (TWAI, MIPI, Touch) is marked TODO.
 *
 * V2 will implement:
 *   - CanRxTask  (Core0, prio 15): TWAI0(VH) + TWAI1(PT) drain to dual queues
 *   - DecodeTask (Core0, prio 10): cooperative loop, same logic as Windows
 *   - LvglTask   (Core1, prio  8): 60Hz, MIPI flush, touch read
 */

extern "C" {
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
}

#include "../../src/vehicle/vehicle_state_service.h"
// TODO V2: #include "twai_driver.h"
// TODO V2: #include "display_driver.h"

extern "C" void app_main(void) {
    // V1: nothing to do — firmware compiles but does not run hardware
    (void)VehicleStateService::Instance();

    // V2 will start tasks here:
    // xTaskCreatePinnedToCore(CanRxTask,   "CanRx",   4096, ..., 15, NULL, 0);
    // xTaskCreatePinnedToCore(DecodeTask,  "Decode",  12288, ..., 10, NULL, 0);
    // xTaskCreatePinnedToCore(LvglTask,    "LVGL",    24576, ...,  8, NULL, 1);

    while (true) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
