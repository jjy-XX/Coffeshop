@echo off
title Coffee Shop Ordering System - Launcher
cd /d "%~dp0"

if not exist "main.py" (
    echo [ERROR] main.py not found. Keep this file in the same folder as main.py.
    echo.
    pause
    exit /b 1
)

where pythonw >nul 2>nul
if not errorlevel 1 (
    start "" pythonw main.py
    exit /b 0
)

where python >nul 2>nul
if not errorlevel 1 (
    start "" python main.py
    exit /b 0
)

echo [ERROR] Python was not found. Please install Python 3.10 or newer,
echo         then run: pip install -r requirements.txt
echo.
pause
exit /b 1
