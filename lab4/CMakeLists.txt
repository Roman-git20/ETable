cmake_minimum_required(VERSION 3.14)

project(
    etable
    VERSION 0.4.0
    DESCRIPTION "Implementing collections and gui"
    LANGUAGES CXX
)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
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
    src/dateTime.cpp
    src/tableIO.cpp
)

target_include_directories(tableLib PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(etable PRIVATE tableLib)

option(RUN_TESTS "Build with tests" OFF)

if (RUN_TESTS)
    target_compile_definitions(etable PRIVATE RUN_TESTS)
    target_compile_options(etable PRIVATE -UNDEBUG)
else()
    find_package(Qt6 REQUIRED COMPONENTS Widgets)

    target_sources(etable PRIVATE
        gui/mainWindow.cpp
        gui/mainWindow.h
        gui/toastNotification.cpp
    )

    target_include_directories(etable PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/gui
    )

    target_link_libraries(etable PRIVATE Qt6::Widgets)
endif()