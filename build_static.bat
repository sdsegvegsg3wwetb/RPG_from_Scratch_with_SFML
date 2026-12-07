@echo off
setlocal

set "CXX=C:\msys64\mingw64\bin\g++.exe"
set "PATH=C:\msys64\mingw64\bin;%PATH%"

set "CXXFLAGS=-std=c++20 -Wall -Wextra -O2 -static"
set "INCLUDE=-Iinc"
set "LIBS=-lsfml-graphics -lsfml-window -lsfml-system"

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
start "" Game.exe --debug

endlocal
