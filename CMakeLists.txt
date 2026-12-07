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

add_library(oracle_engine SHARED src/abi_oracle.cpp)
target_include_directories(oracle_engine PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(oracle_engine PRIVATE matching_engine_api)
set_target_properties(oracle_engine PROPERTIES CXX_VISIBILITY_PRESET hidden)
