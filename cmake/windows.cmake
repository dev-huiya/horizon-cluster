cmake_minimum_required(VERSION 3.20)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    add_compile_options(/utf-8)
else()
    add_compile_options(-Wall -Wextra)
endif()

set(TESLA_WARNING_FLAGS)
if(MSVC)
    set(TESLA_WARNING_FLAGS /W4 /WX)
else()
    set(TESLA_WARNING_FLAGS -Wall -Wextra -Werror)
endif()

include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/cluster_core.cmake)
tesla_run_dbc_codegen()

include(FetchContent)
find_package(SDL2 QUIET)

if(NOT SDL2_FOUND)
    message(STATUS "SDL2 not found - fetching via FetchContent")
    set(SDL_SHARED OFF CACHE BOOL "" FORCE)
    set(SDL_STATIC ON CACHE BOOL "" FORCE)
    set(SDL_TEST OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
        SDL2
        GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
        GIT_TAG        release-2.30.10
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(SDL2)
endif()

if(TARGET SDL2::SDL2)
    set(TESLA_SDL2_TARGET SDL2::SDL2)
elseif(TARGET SDL2-static)
    set(TESLA_SDL2_TARGET SDL2-static)
else()
    message(FATAL_ERROR "SDL2 target not found")
endif()

if(TARGET SDL2::SDL2main)
    set(TESLA_SDL2MAIN_TARGET SDL2::SDL2main)
elseif(TARGET SDL2main)
    set(TESLA_SDL2MAIN_TARGET SDL2main)
endif()

set(LVGL_DIR "${CMAKE_SOURCE_DIR}/third_party/lvgl")
if(NOT EXISTS "${LVGL_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "LVGL submodule missing. Run: git submodule update --init --recursive")
endif()

set(LV_BUILD_CONF_PATH "${CMAKE_SOURCE_DIR}/platform/windows/lv_conf.h"
    CACHE PATH "LVGL configuration file" FORCE)
set(CONFIG_LV_BUILD_DEMOS    OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
add_subdirectory(${LVGL_DIR} lvgl EXCLUDE_FROM_ALL)

set(IMGUI_DIR "${CMAKE_SOURCE_DIR}/third_party/imgui")
if(NOT EXISTS "${IMGUI_DIR}/imgui.h")
    message(FATAL_ERROR "ImGui submodule missing. Run: git submodule update --init --recursive")
endif()

add_library(imgui STATIC
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_sdl2.cpp
    ${IMGUI_DIR}/backends/imgui_impl_sdlrenderer2.cpp
)
target_include_directories(imgui PUBLIC ${IMGUI_DIR} ${IMGUI_DIR}/backends)
target_link_libraries(imgui PUBLIC ${TESLA_SDL2_TARGET})
if(TESLA_SDL2MAIN_TARGET)
    target_link_libraries(imgui PUBLIC ${TESLA_SDL2MAIN_TARGET})
endif()
target_compile_options(imgui PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/W3>
    $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall>
)

add_library(cluster_core STATIC ${TESLA_CLUSTER_CORE_SRCS})
add_dependencies(cluster_core dbc_codegen)
target_include_directories(cluster_core PUBLIC ${TESLA_CLUSTER_CORE_INCLUDES})
target_link_libraries(cluster_core PUBLIC lvgl::lvgl)
target_compile_options(cluster_core PRIVATE ${TESLA_WARNING_FLAGS})

add_executable(tesla_cluster_sim
    platform/windows/main.cpp
    platform/windows/lvgl_task.cpp
    platform/windows/lv_port_sdl.cpp
    platform/windows/virtual_vehicle/virtual_vehicle.cpp
    platform/windows/virtual_vehicle/can_source_task.cpp
    platform/windows/generated/encode_pt.cpp
    platform/windows/generated/encode_vh.cpp
    platform/windows/imgui_controller/mock_controller.cpp
    platform/windows/imgui_controller/signal_monitor.cpp
    platform/windows/scenarios/scenario_normal_drive.cpp
    platform/windows/scenarios/scenario_ap_demo.cpp
)
add_dependencies(tesla_cluster_sim dbc_codegen)
target_include_directories(tesla_cluster_sim PRIVATE
    ${TESLA_CLUSTER_CORE_INCLUDES}
    ${CMAKE_SOURCE_DIR}/platform/windows
    ${LVGL_DIR}
    ${IMGUI_DIR}
    ${IMGUI_DIR}/backends
)
target_link_libraries(tesla_cluster_sim PRIVATE cluster_core imgui lvgl::lvgl ${TESLA_SDL2_TARGET})
if(TESLA_SDL2MAIN_TARGET)
    target_link_libraries(tesla_cluster_sim PRIVATE ${TESLA_SDL2MAIN_TARGET})
endif()
target_compile_options(tesla_cluster_sim PRIVATE ${TESLA_WARNING_FLAGS})

add_executable(tesla_cluster_test
    tests/test_vehicle_state_builder.cpp
)
add_dependencies(tesla_cluster_test dbc_codegen)
target_include_directories(tesla_cluster_test PRIVATE ${TESLA_CLUSTER_CORE_INCLUDES})
target_link_libraries(tesla_cluster_test PRIVATE cluster_core)
target_compile_options(tesla_cluster_test PRIVATE ${TESLA_WARNING_FLAGS})

enable_testing()
add_test(NAME vehicle_state_builder COMMAND tesla_cluster_test)
