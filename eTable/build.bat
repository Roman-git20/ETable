@echo off
cd /d "%~dp0"

set "PATH=D:\Qt\6.11.0\mingw_64\bin;D:\Qt\Tools\mingw1310_64\bin;%PATH%"

cmake --build build

if errorlevel 1 (
    echo.
    echo Build failed!
    exit /b 1
)