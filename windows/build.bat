@echo off
rem Builds gridlock.exe. Needs llvm-mingw:  winget install MartinStorsjo.LLVM-MinGW.UCRT
setlocal
cd /d "%~dp0.."
where clang++ >nul 2>nul
if errorlevel 1 for /d %%p in ("%LOCALAPPDATA%\Microsoft\WinGet\Packages\MartinStorsjo.LLVM-MinGW*") do for /d %%d in ("%%p\llvm-mingw*") do set "PATH=%%d\bin;%PATH%"
where clang++ >nul 2>nul
if errorlevel 1 (
  echo clang++ was not found. Run:  winget install MartinStorsjo.LLVM-MinGW.UCRT
  exit /b 1
)
if not exist build mkdir build
rem x86-64-v3 means any processor since about 2013 with AVX2. Take -march out for older ones.
set FLAGS=--target=x86_64-w64-windows-gnu -std=c++17 -O3 -march=x86-64-v3
echo Building, this takes a minute or two...
windres windows\app.rc -o build\app.o || exit /b 1
clang++ %FLAGS% -c windows\platform.cpp -o build\platform.o || exit /b 1
clang++ %FLAGS% -c gridlock.cpp -o build\gridlock.o || exit /b 1
clang++ --target=x86_64-w64-windows-gnu -static -mwindows -Wl,--stack,16777216 build\gridlock.o build\platform.o build\app.o -o gridlock.exe -lopengl32 -lgdi32 -luser32 -lole32 -lwinmm -lavrt -luuid -ldwmapi || exit /b 1
echo Done: gridlock.exe
