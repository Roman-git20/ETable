cmake_minimum_required(VERSION 3.14)

project(
    etable
    VERSION 1.0.0
    DESCRIPTION "Implementing spreadsheets in C++"
    LANGUAGES CXX
)

add_executable(etable
    src/main.cpp
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

target_compile_options(etable PRIVATE
    $<$<CONFIG:Debug>:-g>
    $<$<CONFIG:Debug>:-O0>
)

add_library(tableLib STATIC 
    src/cell.cpp
)

target_include_directories(tableLib PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(etable PUBLIC tableLib)

option(RUN_TESTS "Build with tests" OFF)

if (RUN_TESTS)
    target_compile_definitions(etable PRIVATE RUN_TESTS)
endif()
