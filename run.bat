@echo off
cd /d "%~dp0"
gcc -std=c99 -Wall -Wextra -Wpedantic main.c Member1\member1.c Member2\member2.c Member3\member3.c -lm -o HSBD.exe
if errorlevel 1 (
  echo Build failed.
  pause
  exit /b 1
)
HSBD.exe
pause
