@echo off
setlocal

set "CXX=C:\msys64\mingw64\bin\g++.exe"
set "PATH=C:\msys64\mingw64\bin;%PATH%"

set "CXXFLAGS=-std=c++20 -Wall -Wextra -g -O0"
set "INCLUDE=-Iinc"
set "LIBS=-lsfml-graphics -lsfml-window -lsfml-system -lsfml-audio"

if not exist bin mkdir bin

echo [BUILD] Compiling...

"%CXX%" %CXXFLAGS% %INCLUDE% src\*.cpp -o bin\Game.exe %LIBS%

if errorlevel 1 (
    echo.
    echo [ERROR] Build failed!
    pause
    exit /b 1
)

echo.
echo [SUCCESS] Build completed!
echo [RUN] Starting Game.exe...

cd bin
Game.exe --debug

if errorlevel 1 (
    echo.
    echo [ERROR] Game exited with an error!
    pause
    exit /b 1
)

endlocal
