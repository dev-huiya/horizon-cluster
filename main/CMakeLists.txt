# ESP-IDF main component — shared cluster_core + ESP32 platform layer.
# Hardware drivers are stubs in V1; V2 replaces TWAI / MIPI / touch only under platform/esp32/.

find_program(PYTHON3 python3 python REQUIRED)
execute_process(
    COMMAND ${PYTHON3}
        "${CMAKE_SOURCE_DIR}/tools/dbc_codegen.py"
        "--dbc"     "${CMAKE_SOURCE_DIR}/tools/Model3CAN.dbc"
        "--out-src" "${CMAKE_SOURCE_DIR}/src/can/generated"
        "--out-win" "${CMAKE_SOURCE_DIR}/platform/windows/generated"
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    COMMAND_ERROR_IS_FATAL ANY
)

set(CLUSTER_CORE_SRCS
    "${CMAKE_SOURCE_DIR}/src/can/generated/decode_pt.cpp"
    "${CMAKE_SOURCE_DIR}/src/can/generated/decode_vh.cpp"
    "${CMAKE_SOURCE_DIR}/src/core/decode_task.cpp"
    "${CMAKE_SOURCE_DIR}/src/vehicle/vehicle_state_builder.cpp"
    "${CMAKE_SOURCE_DIR}/src/vehicle/vehicle_state_service.cpp"
    "${CMAKE_SOURCE_DIR}/src/ui/cluster_screen.cpp"
)

# Generated UI assets (Pretendard fonts + telltale icons), committed under
# src/ui/generated/. Produced by tools/gen_assets.py. These are C files.
file(GLOB UI_GENERATED_SRCS "${CMAKE_SOURCE_DIR}/src/ui/generated/*.c")
list(APPEND CLUSTER_CORE_SRCS ${UI_GENERATED_SRCS})

set(ESP32_PLATFORM_SRCS
    "${CMAKE_SOURCE_DIR}/platform/esp32/app_main.cpp"
    "${CMAKE_SOURCE_DIR}/platform/esp32/decode_task_launcher.cpp"
    "${CMAKE_SOURCE_DIR}/platform/esp32/lvgl_task.cpp"
    "${CMAKE_SOURCE_DIR}/platform/esp32/twai_driver.cpp"
    "${CMAKE_SOURCE_DIR}/platform/esp32/display_driver.cpp"
    "${CMAKE_SOURCE_DIR}/platform/esp32/touch_driver.cpp"
)

idf_component_register(
    SRCS
        ${CLUSTER_CORE_SRCS}
        ${ESP32_PLATFORM_SRCS}
    INCLUDE_DIRS
        "${CMAKE_SOURCE_DIR}/src"
        "${CMAKE_SOURCE_DIR}/src/can/generated"
        "${CMAKE_SOURCE_DIR}/platform/esp32"
    REQUIRES
        lvgl
        freertos
        esp_timer
)

target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror)
