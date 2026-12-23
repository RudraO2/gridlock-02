#!/bin/bash
# Plays the real game code by script on Linux: no window, no sound, no graphics card. Builds when something changed (a minute), then runs a test in seconds.
#   bash tools/lab/lab.sh <test> [arguments]        tests: see tests.inc         LAB_O=0|1|2 optimisation (1)   LAB_F=-fsanitize=address,undefined   LAB_B=1 build only
#   Pictures (Mesa draws them, some seconds each) go to work/lab-pics or LAB_PICS; LAB_SIZE=1280x720; LAB_ES=1 through OpenGL ES as on a phone
set -e; cd "$(dirname "$0")/../.."; O="${LAB_O:-1}"; B="work/lab-$O${LAB_F:+-x}"; mkdir -p "$B"; F="-std=c++17 -O$O -g1 -march=x86-64-v3 -DGRIDLOCK_LAB -Iwindows $LAB_F"
old() { local t="$1" f; shift; [ -f "$t" ] || return 0; for f in "$@"; do [ "$f" -nt "$t" ] && return 0; done; return 1; }
S="shared/platform_api.h android/platform.h windows/gl_names.h"
if old "$B/platform.o" android/platform.cpp android/truetype.inc shared/painter.inc shared/lettering.inc $S; then clang++ $F -c android/platform.cpp -o "$B/platform.o" & fi
if old "$B/es.o" android/es.cpp $S; then clang++ $F -c android/es.cpp -o "$B/es.o" & fi
if old "$B/lab.o" gridlock.cpp tools/lab/*.cpp tools/lab/*.inc $S; then echo "building ..." >&2; clang++ $F -w -ferror-limit=6 -c tools/lab/lab.cpp -o "$B/lab.new" && mv "$B/lab.new" "$B/lab.o"; fi
wait
if old "$B/lab" "$B/lab.o" "$B/platform.o" "$B/es.o"; then clang++ $F "$B/lab.o" "$B/platform.o" "$B/es.o" -o "$B/lab" -lpthread -ldl; fi
[ -z "$LAB_B" ] || exit 0
mkdir -p "${LAB_PICS:=work/lab-pics}"; export LAB_PICS
GRIDLOCK_ROOT="$PWD" exec "$B/lab" "$@"
