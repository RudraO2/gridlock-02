#!/bin/bash
# Plays the real game code by script on Linux: no window, no sound, no graphics card. Builds when something changed (a minute and a half on four cores), then runs a test in seconds.
#   bash tools/lab/lab.sh <test> [arguments]        tests: see lab.cpp         LAB_O=0|1|2 optimisation (1)   LAB_F=-fsanitize=address,undefined   LAB_B=1 build only
#   Pictures (Mesa draws them, some seconds each) go to work/lab-pics or LAB_PICS; LAB_SIZE=1280x720; LAB_ES=1 through OpenGL ES as on a phone
# Ends with an error when the compiler complains. What is changed while it builds is built the next time. May be called several times at once, also from several worktrees:
# no more than two of them build at the same time, or nobody gets anywhere.
set -e -o pipefail; cd "$(dirname "$0")/../.."; O="${LAB_O:-1}"; B="work/lab-$O${LAB_F:+-x}"; mkdir -p "$B"
C="-O$O -march=x86-64-v3 $LAB_F"; F="-std=c++17 $C -DGRIDLOCK_LAB -Iwindows"; L="$(dirname "$(readlink -f "$(command -v clang++)")")"
old() { local t="$1" f; shift; [ -f "$t" ] || return 0; for f in "$@"; do [ "$f" -nt "$t" ] && return 0; done; return 1; }
S="shared/platform_api.h android/platform.h windows/gl_names.h"
whole() { clang++ $F -g1 -w -ferror-limit=6 -c tools/lab/lab.cpp -o "$B/lab.o"; clang++ $F "$B/lab.o" "$B/platform.o" "$B/es.o" -o "$B/lab.new" -lpthread -ldl; }
# One file of 90,000 lines keeps one core busy for four minutes. So its functions are dealt out to eight modules, which all cores make at once; small functions still reach into every one of them (ThinLTO).
dealt() {
  local d="$B/parts"; rm -rf "$d"; mkdir "$d"
  clang++ $F -w -ferror-limit=6 -Xclang -disable-llvm-passes -emit-llvm -c tools/lab/lab.cpp -o "$d/all"
  "$L/opt" -disable-verify -passes=always-inline,internalize -internalize-public-api-list=main "$d/all" -o "$d/own"; rm "$d/all"
  "$L/llvm-split" -j 8 "$d/own" -o "$d/p"; rm "$d/own"
  ls "$d"/p* | xargs -P "$(nproc)" -I{} clang++ $C -flto=thin -c -x ir {} -o {}.o
  clang++ $C -flto=thin -fuse-ld=lld "$d"/p*.o "$B/platform.o" "$B/es.o" -o "$B/lab.new" -lpthread -ldl; rm -r "$d"
}
exec 9> "$B/lock"; flock 9      # whoever comes while another one builds waits for it, and then finds everything built
if old "$B/platform.o" android/platform.cpp android/truetype.inc shared/painter.inc shared/lettering.inc $S; then clang++ $F -c android/platform.cpp -o "$B/platform.o"; fi
if old "$B/es.o" android/es.cpp $S; then clang++ $F -c android/es.cpp -o "$B/es.o"; fi
if old "$B/lab" gridlock.cpp tools/lab/*.cpp tools/lab/*.inc "$B/platform.o" "$B/es.o" $S; then
  exec 8> "/tmp/gridlock-build.1"; flock -n 8 || { exec 8> "/tmp/gridlock-build.2"; flock 8; }
  echo "building ..." >&2; touch "$B/begun"
  if [ -z "$LAB_F" ] && [ "$O" != 0 ] && [ -x "$L/opt" ] && [ -x "$L/llvm-split" ] && [ -x "$L/ld.lld" ]; then dealt; else whole; fi
  touch -r "$B/begun" "$B/lab.new"; mv "$B/lab.new" "$B/lab"; exec 8>&-
fi
exec 9>&-
[ -z "$LAB_B" ] || exit 0
mkdir -p "${LAB_PICS:=work/lab-pics}"; export LAB_PICS
GRIDLOCK_ROOT="$PWD" exec "$B/lab" "$@"
