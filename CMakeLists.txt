cmake_minimum_required(VERSION 3.29)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
project(l9_trigger_finder VERSION 1.0.0 LANGUAGES CXX)

add_library(${PROJECT_NAME} SHARED src/core.cpp src/editor.cpp src/popup.cpp src/main.cpp)

add_subdirectory($ENV{GEODE_SDK} ${CMAKE_CURRENT_BINARY_DIR}/geode)
setup_geode_mod(${PROJECT_NAME} DONT_INSTALL)
