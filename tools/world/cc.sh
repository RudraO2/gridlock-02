#!/bin/bash
# Small console programs only. Takes the same lock as agents/build.sh, so one compile runs at a time.
A="$1"; shift; L="$A/.lock"
while ! mkdir "$L" 2>/dev/null; do sleep 2; done
trap 'rmdir "$L" 2>/dev/null' EXIT
: # clang of llvm-mingw must be on PATH, see tools/setup.sh
clang++ --target=x86_64-w64-windows-gnu -std=c++17 -O1 -static -w "$@"
