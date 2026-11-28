@echo on
cd /d "%~dp0"

set "PATH=D:\Qt\6.11.0\mingw_64\bin;D:\Qt\Tools\mingw1310_64\bin;%PATH%"

start "" /b "build\etable.exe" --gui