@echo off
REM Win32 Snake Game - Build Script
REM Requires Visual Studio Developer Command Prompt or vcvars64.bat

cl /EHsc /W4 /O2 main.cpp user32.lib gdi32.lib winmm.lib /Fe:snake.exe

if %ERRORLEVEL% EQU 0 (
    echo Build successful: snake.exe
) else (
    echo Build failed with error code %ERRORLEVEL%
)
