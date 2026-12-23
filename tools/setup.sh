#!/bin/bash
# Linux x86-64: fetches the compiler that builds the Windows game. Needs curl, tar and xz. Windows: winget install MartinStorsjo.LLVM-MinGW.UCRT
set -e; cd "$(dirname "$0")/.."; V=20261215; N=llvm-mingw-$V-ucrt-ubuntu-22.04-x86_64
[ -x .toolchain/$N/bin/clang++ ] || { mkdir -p .toolchain; curl -fL --retry 3 "https://github.com/mstorsjo/llvm-mingw/releases/download/$V/$N.tar.xz" | tar xJ -C .toolchain; }
.toolchain/$N/bin/clang++ --version | head -1; echo "ready: bash tools/check.sh"
