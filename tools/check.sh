#!/bin/bash
# Compiles the Windows game on Windows (Git Bash) or Linux.   tools/check.sh [check|O1|O2|O3]   check = syntax and types only, the rest writes build/test.exe
cd "$(dirname "$0")/.." || exit 1; M="${1:-check}"
D=$(ls -d "$PWD"/.toolchain/llvm-mingw*/bin "${LOCALAPPDATA:-/none}"/Microsoft/WinGet/Packages/MartinStorsjo*/llvm-mingw*/bin 2>/dev/null | head -1); [ -n "$D" ] && { command -v cygpath >/dev/null && D=$(cygpath -u "$D"); PATH="$D:$PATH"; }
T=x86_64-w64-windows-gnu; command -v clang++ >/dev/null || { echo "no compiler: run tools/setup.sh"; exit 2; }
F="--target=$T -std=c++17 -march=x86-64-v3"
if [ "$M" = check ]; then clang++ $F -fsyntax-only gridlock.cpp && clang++ $F -fsyntax-only windows/platform.cpp && echo "syntax ok"; exit; fi
mkdir -p build; set -e
W=windres; command -v x86_64-w64-mingw32-windres >/dev/null && W=x86_64-w64-mingw32-windres
$W windows/app.rc -o build/app.o
clang++ $F -$M -c windows/platform.cpp -o build/platform.o & p=$!
clang++ $F -$M -c gridlock.cpp -o build/gridlock.o; wait $p
clang++ --target=$T -static -mwindows -Wl,--stack,16777216 build/gridlock.o build/platform.o build/app.o -o build/test.exe -lopengl32 -lgdi32 -luser32 -lole32 -lwinmm -lavrt -luuid -ldwmapi
echo "built build/test.exe"
