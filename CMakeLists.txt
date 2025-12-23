# BLE Pokemon Collector
# ESP-IDF project for Waveshare ESP32-S3-Touch-LCD-2.8

cmake_minimum_required(VERSION 3.16)

set(EXTRA_COMPONENT_DIRS
    ${CMAKE_CURRENT_SOURCE_DIR}/components
)

# Exclude components not used by this project (helps with clang compatibility)
if(IDF_TOOLCHAIN STREQUAL "clang")
    set(EXCLUDE_COMPONENTS "wifi_provisioning" CACHE STRING "Components to exclude")
endif()

# Apply -Oz for clang when CLANG_OZ env var is set
if(DEFINED ENV{CLANG_OZ})
    message(STATUS "Clang -Oz optimization enabled")
    # These get appended to compile commands, -Oz at end overrides -Os
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Oz" CACHE STRING "" FORCE)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Oz" CACHE STRING "" FORCE)
endif()

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(ble_pokemon)

# Apply clang compiler workarounds if building with clang
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/clang_workarounds.cmake")
    include(${CMAKE_CURRENT_SOURCE_DIR}/clang_workarounds.cmake)
    apply_clang_workarounds()
endif()
