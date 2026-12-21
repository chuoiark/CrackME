@echo off
setlocal
g++ -std=c++17 -O2 -Wall -Wextra -finput-charset=UTF-8 -municode -mwindows src/main.cpp src/challenge.cpp -o BananaCrackMe.exe -lcomctl32 -lgdi32 -luser32
if %ERRORLEVEL% neq 0 (
    echo Build failed!
    exit /b %ERRORLEVEL%
)
echo Build succeeded: BananaCrackMe.exe
