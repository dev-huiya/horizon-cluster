# ESP-IDF component CMakeLists.txt
# V1: scaffold only — compiles cluster_core + stub app_main, no hardware.
# V2: add TWAI driver, MIPI display, touch, FreeRTOS tasks.

cmake_minimum_required(VERSION 3.16)

# Codegen — also needed for ESP32 build (decode_*.cpp, signal_cache.h)
find_program(PYTHON3 python3 python)
if(PYTHON3)
    execute_process(
        COMMAND ${PYTHON3}
            "${CMAKE_SOURCE_DIR}/tools/dbc_codegen.py"
            "--dbc"     "${CMAKE_SOURCE_DIR}/docs/Model3CAN.dbc"
            "--out-src" "${CMAKE_SOURCE_DIR}/src/can/generated"
            "--out-win" "${CMAKE_SOURCE_DIR}/platform/windows/generated"
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    )
endif()

# cluster_core sources shared with Windows sim
set(CLUSTER_CORE_SRCS
    "${CMAKE_SOURCE_DIR}/src/can/generated/decode_pt.cpp"
    "${CMAKE_SOURCE_DIR}/src/can/generated/decode_vh.cpp"
    "${CMAKE_SOURCE_DIR}/src/vehicle/vehicle_state_builder.cpp"
    "${CMAKE_SOURCE_DIR}/src/vehicle/vehicle_state_service.cpp"
    "${CMAKE_SOURCE_DIR}/src/ui/cluster_screen.cpp"
)

# ESP32 platform sources
set(ESP32_SRCS
    "${CMAKE_SOURCE_DIR}/platform/esp32/app_main.cpp"
)

idf_component_register(
    SRCS
        ${CLUSTER_CORE_SRCS}
        ${ESP32_SRCS}
    INCLUDE_DIRS
        "${CMAKE_SOURCE_DIR}/src"
        "${CMAKE_SOURCE_DIR}/src/can/generated"
    REQUIRES
        freertos
        # V2: driver esp_lcd esp_timer
)
