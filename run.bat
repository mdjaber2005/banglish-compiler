@echo off
setlocal
cd /d "%~dp0"

if not exist build mkdir build
g++ -std=c++17 -O2 -o build\banglish_server.exe ^
    backend\main.cpp backend\lexer.cpp backend\parser.cpp ^
    backend\semantic.cpp backend\interpreter.cpp ^
    -lws2_32

if errorlevel 1 (
  echo Build FAILED.
  pause
  exit /b 1
)

echo Build OK. Opening http://localhost:8080
start "" http://localhost:8080
build\banglish_server.exe
