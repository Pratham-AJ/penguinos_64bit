@echo off
REM ============================================================================
REM PenguinOS 64-bit Build Script (Windows with WSL/WSL2)
REM Builds a 64-bit bootable OS with FAT32 file system
REM ============================================================================

setlocal enabledelayedexpansion

echo.
echo ========================================
echo   PenguinOS 64-bit Build System
echo   Windows / WSL2 Edition
echo ========================================
echo.

REM Check if WSL is available
wsl --list >nul 2>&1
if errorlevel 1 (
    echo [ERROR] WSL is not installed or not accessible
    echo Please install WSL2 with Ubuntu: https://docs.microsoft.com/en-us/windows/wsl/
    pause
    exit /b 1
)

echo [1/2] Checking WSL Ubuntu installation...

REM Check for Ubuntu
for /f "tokens=*" %%i in ('wsl --list ^| findstr /i ubuntu') do set WSL_DISTRO=%%i

if "!WSL_DISTRO!"=="" (
    echo [ERROR] Ubuntu not found in WSL installations
    echo Install Ubuntu from Microsoft Store and try again
    pause
    exit /b 1
)

echo [OK] Found: !WSL_DISTRO!
echo.

echo [2/2] Building in WSL Ubuntu...
echo.

cd %~dp0

REM Run build script in WSL
wsl bash -c "cd $(wslpath '%cd%') && bash build_64bit.sh"

if errorlevel 1 (
    echo.
    echo [ERROR] Build failed in WSL
    pause
    exit /b 1
)

echo.
echo ========================================
echo   Build Complete!
echo ========================================
echo.
echo ISO Image: build\os.iso
echo.
echo To test with QEMU on Windows:
echo   1. Install QEMU: https://www.qemu.org/download/
echo   2. Run: qemu-system-x86_64.exe -cdrom build\os.iso -m 2G -vga vmware
echo.
pause
