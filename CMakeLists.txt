# BLE Pokemon Collector
# ESP-IDF project for Waveshare ESP32-S3-Touch-LCD-2.8

cmake_minimum_required(VERSION 3.16)

set(EXTRA_COMPONENT_DIRS
    ${CMAKE_CURRENT_SOURCE_DIR}/components
)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(ble_pokemon)
