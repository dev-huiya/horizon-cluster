cmake_minimum_required(VERSION 3.20)
project(tesla_cluster_sim CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---------------------------------------------------------------------------
# Codegen — run dbc_codegen.py before building any targets
# ---------------------------------------------------------------------------
find_package(Python3 REQUIRED COMPONENTS Interpreter)

set(CODEGEN_SCRIPT "${CMAKE_SOURCE_DIR}/tools/dbc_codegen.py")
set(CODEGEN_OUT_SRC "${CMAKE_SOURCE_DIR}/src/can/generated")
set(CODEGEN_OUT_WIN "${CMAKE_SOURCE_DIR}/platform/windows/generated")

add_custom_command(
    OUTPUT
        "${CODEGEN_OUT_SRC}/signal_cache.h"
        "${CODEGEN_OUT_SRC}/decode_pt.cpp"
        "${CODEGEN_OUT_SRC}/decode_vh.cpp"
        "${CODEGEN_OUT_WIN}/encode_pt.cpp"
        "${CODEGEN_OUT_WIN}/encode_vh.cpp"
    COMMAND ${Python3_EXECUTABLE} "${CODEGEN_SCRIPT}"
            "--dbc" "${CMAKE_SOURCE_DIR}/docs/Model3CAN.dbc"
            "--out-src" "${CODEGEN_OUT_SRC}"
            "--out-win" "${CODEGEN_OUT_WIN}"
    DEPENDS "${CODEGEN_SCRIPT}"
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

# ---------------------------------------------------------------------------
# Third-party: LVGL
# Expected location: third_party/lvgl  (clone of lvgl v9)
# ---------------------------------------------------------------------------
set(LVGL_DIR "${CMAKE_SOURCE_DIR}/third_party/lvgl")
if(NOT EXISTS "${LVGL_DIR}/CMakeLists.txt")
    message(WARNING
        "LVGL not found at ${LVGL_DIR}.\n"
        "Run: git submodule add https://github.com/lvgl/lvgl third_party/lvgl\n"
        "Then: git -C third_party/lvgl checkout release/v9.2")
endif()

if(EXISTS "${LVGL_DIR}/CMakeLists.txt")
    # Copy lv_conf.h into lvgl directory if not present
    if(NOT EXISTS "${LVGL_DIR}/lv_conf.h")
        configure_file(
            "${CMAKE_SOURCE_DIR}/platform/windows/lv_conf.h"
            "${LVGL_DIR}/lv_conf.h"
            COPYONLY
        )
    endif()
    add_subdirectory(${LVGL_DIR} lvgl EXCLUDE_FROM_ALL)
endif()

# ---------------------------------------------------------------------------
# Third-party: SDL2
# ---------------------------------------------------------------------------
find_package(SDL2 REQUIRED)

# ---------------------------------------------------------------------------
# Third-party: ImGui
# Expected location: third_party/imgui
# ---------------------------------------------------------------------------
set(IMGUI_DIR "${CMAKE_SOURCE_DIR}/third_party/imgui")
if(NOT EXISTS "${IMGUI_DIR}/imgui.h")
    message(WARNING
        "ImGui not found at ${IMGUI_DIR}.\n"
        "Run: git submodule add https://github.com/ocornut/imgui third_party/imgui")
endif()

if(EXISTS "${IMGUI_DIR}/imgui.h")
    add_library(imgui STATIC
        "${IMGUI_DIR}/imgui.cpp"
        "${IMGUI_DIR}/imgui_draw.cpp"
        "${IMGUI_DIR}/imgui_tables.cpp"
        "${IMGUI_DIR}/imgui_widgets.cpp"
        "${IMGUI_DIR}/backends/imgui_impl_sdl2.cpp"
        "${IMGUI_DIR}/backends/imgui_impl_sdlrenderer2.cpp"
    )
    target_include_directories(imgui PUBLIC
        "${IMGUI_DIR}"
        "${IMGUI_DIR}/backends"
        ${SDL2_INCLUDE_DIRS}
    )
    target_link_libraries(imgui PUBLIC ${SDL2_LIBRARIES})
endif()

# ---------------------------------------------------------------------------
# cluster_core — shared static library (ESP32 + Windows)
# ---------------------------------------------------------------------------
add_library(cluster_core STATIC
    # CAN
    src/can/generated/decode_pt.cpp
    src/can/generated/decode_vh.cpp

    # Vehicle
    src/vehicle/vehicle_state_builder.cpp
    src/vehicle/vehicle_state_service.cpp

    # UI
    src/ui/cluster_screen.cpp
)
add_dependencies(cluster_core dbc_codegen)

target_include_directories(cluster_core PUBLIC
    "${CMAKE_SOURCE_DIR}/src"
    "${CMAKE_SOURCE_DIR}/src/can/generated"
)

if(TARGET lvgl)
    target_link_libraries(cluster_core PUBLIC lvgl)
    target_include_directories(cluster_core PUBLIC "${LVGL_DIR}")
endif()

# ---------------------------------------------------------------------------
# Windows simulator executable
# ---------------------------------------------------------------------------
if(EXISTS "${IMGUI_DIR}/imgui.h" AND TARGET lvgl)

    # LVGL SDL driver (bundled with LVGL or written manually)
    set(LVGL_SDL_DRIVER "${CMAKE_SOURCE_DIR}/platform/windows/lv_port_sdl.cpp")

    add_executable(tesla_cluster_sim
        platform/windows/main.cpp
        platform/windows/decode_task.cpp
        platform/windows/lvgl_task.cpp
        platform/windows/virtual_vehicle/virtual_vehicle.cpp
        platform/windows/virtual_vehicle/can_source_task.cpp
        platform/windows/generated/encode_pt.cpp
        platform/windows/generated/encode_vh.cpp
        platform/windows/imgui_controller/mock_controller.cpp
        platform/windows/imgui_controller/signal_monitor.cpp
        platform/windows/scenarios/scenario_normal_drive.cpp
        platform/windows/scenarios/scenario_ap_demo.cpp
    )
    if(EXISTS "${LVGL_SDL_DRIVER}")
        target_sources(tesla_cluster_sim PRIVATE "${LVGL_SDL_DRIVER}")
    endif()

    add_dependencies(tesla_cluster_sim dbc_codegen)

    target_include_directories(tesla_cluster_sim PRIVATE
        "${CMAKE_SOURCE_DIR}/src"
        "${CMAKE_SOURCE_DIR}/src/can/generated"
        "${CMAKE_SOURCE_DIR}/platform/windows"
        "${LVGL_DIR}"
        "${IMGUI_DIR}"
        "${IMGUI_DIR}/backends"
        ${SDL2_INCLUDE_DIRS}
    )

    target_link_libraries(tesla_cluster_sim PRIVATE
        cluster_core
        imgui
        lvgl
        ${SDL2_LIBRARIES}
    )

    if(WIN32)
        # Link SDL2main for WinMain entry point
        target_link_libraries(tesla_cluster_sim PRIVATE SDL2::SDL2main)
    endif()

else()
    message(STATUS "Skipping tesla_cluster_sim — LVGL or ImGui not found.")
endif()
