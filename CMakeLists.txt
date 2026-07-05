cmake_minimum_required(VERSION 3.16)

# ---------------------------------------------------------------------------
# Dual-target root CMakeLists.txt
#
#   Windows Simulator : cmake -B build-win && cmake --build build-win
#   ESP32-P4 Firmware : idf.py set-target esp32p4 && idf.py build
#
# Platform code lives ONLY under platform/windows and platform/esp32.
# Shared logic lives ONLY under src/.
# ---------------------------------------------------------------------------

get_filename_component(_TESLA_BINARY_DIR_NAME "${CMAKE_BINARY_DIR}" NAME)

if(_TESLA_BINARY_DIR_NAME STREQUAL "build-win" OR TESLA_BUILD_WINDOWS)
    project(tesla_cluster_sim CXX)
    include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/windows.cmake)
    return()
endif()

if(NOT DEFINED ENV{IDF_PATH})
    message(FATAL_ERROR
        "IDF_PATH is not set.\n"
        "For ESP32 firmware:\n"
        "  . $IDF_PATH/export.sh   (or export.ps1 on Windows)\n"
        "  idf.py set-target esp32p4\n"
        "  idf.py build\n"
        "For Windows simulator:\n"
        "  cmake -B build-win\n"
        "  cmake --build build-win --config Debug")
endif()

set(EXTRA_COMPONENT_DIRS ${CMAKE_CURRENT_LIST_DIR}/third_party)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(tesla_cluster)
