cmake_minimum_required(VERSION 3.25)

project(flash1_lob
    VERSION 0.0.1
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_library(matching_engine_api INTERFACE)
target_include_directories(matching_engine_api
    INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}/third_party
)
