# Shared cluster_core sources (Windows + ESP32).
# Platform-specific code must NOT be listed here.

set(TESLA_CLUSTER_CORE_SRCS
    ${CMAKE_SOURCE_DIR}/src/can/generated/decode_pt.cpp
    ${CMAKE_SOURCE_DIR}/src/can/generated/decode_vh.cpp
    ${CMAKE_SOURCE_DIR}/src/core/decode_task.cpp
    ${CMAKE_SOURCE_DIR}/src/vehicle/vehicle_state_builder.cpp
    ${CMAKE_SOURCE_DIR}/src/vehicle/vehicle_state_service.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/cluster_screen.cpp
)

# Generated UI assets (Pretendard fonts + telltale icons), produced by
# tools/gen_assets.py and committed to src/ui/generated/. These are C files.
file(GLOB TESLA_UI_GENERATED_SRCS CONFIGURE_DEPENDS
    ${CMAKE_SOURCE_DIR}/src/ui/generated/*.c)
list(APPEND TESLA_CLUSTER_CORE_SRCS ${TESLA_UI_GENERATED_SRCS})

set(TESLA_CLUSTER_CORE_INCLUDES
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/src/can/generated
)

function(tesla_run_dbc_codegen)
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    set(CODEGEN_SCRIPT "${CMAKE_SOURCE_DIR}/tools/dbc_codegen.py")
    set(CODEGEN_OUT_SRC "${CMAKE_SOURCE_DIR}/src/can/generated")
    set(CODEGEN_OUT_WIN "${CMAKE_SOURCE_DIR}/platform/windows/generated")
    set(CODEGEN_DBC     "${CMAKE_SOURCE_DIR}/tools/Model3CAN.dbc")

    add_custom_command(
        OUTPUT
            "${CODEGEN_OUT_SRC}/signal_cache.h"
            "${CODEGEN_OUT_SRC}/decode_pt.cpp"
            "${CODEGEN_OUT_SRC}/decode_vh.cpp"
            "${CODEGEN_OUT_WIN}/encode_pt.cpp"
            "${CODEGEN_OUT_WIN}/encode_vh.cpp"
        COMMAND ${Python3_EXECUTABLE} "${CODEGEN_SCRIPT}"
                "--dbc" "${CODEGEN_DBC}"
                "--out-src" "${CODEGEN_OUT_SRC}"
                "--out-win" "${CODEGEN_OUT_WIN}"
        DEPENDS "${CODEGEN_SCRIPT}" "${CODEGEN_DBC}"
        COMMENT "Running DBC codegen..."
        VERBATIM
    )

    add_custom_target(dbc_codegen ALL DEPENDS
        "${CODEGEN_OUT_SRC}/signal_cache.h"
        "${CODEGEN_OUT_SRC}/decode_pt.cpp"
        "${CODEGEN_OUT_SRC}/decode_vh.cpp"
        "${CODEGEN_OUT_WIN}/encode_pt.cpp"
        "${CODEGEN_OUT_WIN}/encode_vh.cpp"
    )
endfunction()
