@echo off
title JARVIS Core AI Companion
cd /d "%~dp0pc_app"

echo ============================================
echo        JARVIS Core - AI Companion
echo ============================================
echo.

REM Check if Python is installed
python --version >nul 2>&1
if %errorlevel% neq 0 (
    echo [ERROR] Python is not installed or not in PATH.
    echo Please install Python 3.10+ from https://python.org
    pause
    exit /b 1
)

REM Create virtual environment if it doesn't exist
if not exist "venv" (
    echo [*] Creating virtual environment...
    python -m venv venv
    if %errorlevel% neq 0 (
        echo [ERROR] Failed to create virtual environment.
        pause
        exit /b 1
    )
)

echo [*] Activating virtual environment...
call venv\Scripts\activate.bat

REM Install dependencies
echo [*] Installing dependencies...
pip install -q --upgrade pip
pip install -q aiohttp websockets flask flask-cors psutil pycaw comtypes pyaudio speechrecognition edge-tts pygame pillow

if %errorlevel% neq 0 (
    echo.
    echo [WARNING] Some packages failed to install.
    echo The app may still work with limited functionality.
)

echo [*] Starting JARVIS Core...
echo.
python main.py

if %errorlevel% neq 0 (
    echo.
    echo [ERROR] JARVIS Core exited with code %errorlevel%
    pause
)

call venv\Scripts\deactivate.bat
