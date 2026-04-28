@echo off
setlocal enabledelayedexpansion

echo === PenguinOS Professional Asset Generator ===

REM Create resources directory
if not exist "..\resources" mkdir ..\resources

REM Try to compile and run C generator
where gcc >nul 2>&1
if !errorlevel! equ 0 (
    echo [*] Compiling asset generator...
    gcc -O2 generate_assets.c -o generate_assets.exe
    if !errorlevel! equ 0 (
        echo [+] Compilation successful
        echo [*] Generating assets...
        generate_assets.exe
        exit /b 0
    )
)

REM Fallback: Use Python if available
where python >nul 2>&1
if !errorlevel! equ 0 (
    echo [*] Using Python asset manager...
    python asset_manager.py
    exit /b 0
)

echo [-] No suitable asset generator found
echo [*] Please install gcc or Python3
exit /b 1
