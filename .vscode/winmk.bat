@echo off
setlocal
if "%~1"=="" (
    echo Usage: winmk.bat -C apps/spp_and_le/board/bd19 ^<target^>
    exit /b 2
)
set "SCRIPT_PATH=%~dp0"
set "PATH=%SCRIPT_PATH%..\tools\utils;%PATH%"
make -j %NUMBER_OF_PROCESSORS% %*
