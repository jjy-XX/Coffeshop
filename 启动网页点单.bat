@echo off
setlocal
title MEOW COFFEE - Web Ordering System
cd /d "%~dp0"

rem Pick the .html file in this folder (avoids non-ASCII literals inside a .bat)
set "PAGE="
for %%F in ("%~dp0*.html") do set "PAGE=%%~fF"

if not defined PAGE (
    echo [ERROR] No .html file found in this folder.
    echo         Keep this .bat next to your html file.
    pause
    exit /b 1
)

echo Opening: %PAGE%
start "" "%PAGE%"
exit /b 0
