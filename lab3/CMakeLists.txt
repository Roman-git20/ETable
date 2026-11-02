cmake_minimum_required(VERSION 3.14)

project(
    etable
    VERSION 0.3.0
    DESCRIPTION "Implementing spreadsheets in C++"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(etable
    src/main.cpp
)

target_compile_options(etable PRIVATE
    $<$<CONFIG:Debug>:-g>
    $<$<CONFIG:Debug>:-O0>
)

add_library(tableLib STATIC 
    src/cell.cpp
    src/formulaCell.cpp
    src/table.cpp
    src/cellName.cpp
)

target_include_directories(tableLib PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(etable PRIVATE tableLib)

option(RUN_TESTS "Build with tests" OFF)
option(CONSOLE_MODE "Build with console interface" OFF)

if (RUN_TESTS)
    target_compile_definitions(etable PRIVATE RUN_TESTS)
endif()

if (CONSOLE_MODE)
    target_compile_definitions(etable PRIVATE CONSOLE_MODE)
endif()