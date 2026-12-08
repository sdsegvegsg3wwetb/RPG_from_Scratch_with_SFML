@echo off

echo [RUN] Starting Game.exe...

cd bin
Game.exe --debug

if errorlevel 1 (
    echo.
    echo [ERROR] Game exited with an error!
    pause
    exit /b 1
)

pause
