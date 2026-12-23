#!/bin/bash
# capture.sh <worktree> [switches]: takes pictures of the game in that folder and measures them. README.txt has the switches.
T="$(cd "$(dirname "$0")" && pwd)"; A="$(cd "$T/../../.." && pwd)"; L="$A/.lock"
[ -f "$1/gridlock.cpp" ] || { echo "usage: capture.sh <worktree> [switches], see $T/README.txt"; exit 2; }
W="$(cd "$1" && pwd)"; shift
O="$A/shots/$(basename "$W")"; S="$T/shots.txt"; LEVEL=2; BUILD=auto; RUN=1; REST=()
while [ $# -gt 0 ]; do
  case "$1" in
    -o) O="$2"; shift ;;
    -s) S="$2"; shift ;;
    -O) LEVEL="$2"; shift ;;
    -b) RUN=0 ;;
    -n) BUILD=no ;;
    -x) BUILD=no; EXE="$2"; shift ;;
    -g) REST+=(-g "$(cygpath -m "$2")"); shift ;;
    -p|-f) REST+=("$1") ;;
    -k|-a|-t|-z) REST+=("$1" "$2"); shift ;;
    *) echo "unknown switch $1, see $T/README.txt"; exit 2 ;;
  esac
  shift
done
D=$(ls -d /c/Users/*/AppData/Local/Microsoft/WinGet/Packages/MartinStorsjo*/llvm-mingw*/bin | head -1); export PATH="$D:$PATH"
B="$W/build/capture"; mkdir -p "$B" "$O"
w() { cygpath -m "$1"; }
# One compile or picture run at a time on this laptop, shared with build.sh.
while ! mkdir "$L" 2>/dev/null; do [ -n "$(find "$L" -maxdepth 0 -mmin +15 2>/dev/null)" ] && rmdir "$L" 2>/dev/null; sleep 2; done
ID=$(stat -c %i "$L")
release() {  # the folder cannot be removed while somebody else looks at it: try again, but only as long as it is still ours
  local i; for i in $(seq 50); do [ "$(stat -c %i "$L" 2>/dev/null)" = "$ID" ] || return; rmdir "$L" 2>/dev/null && return; sleep .1; done
}
trap release EXIT

E="$B/capture.exe"
if [ $BUILD != no ]; then
  F="--target=x86_64-w64-windows-gnu -std=c++17 -O$LEVEL -march=x86-64-v3 -w"
  # What Game::draw does before the lettering, with a mark before every part of it.
  tr -d '\r' < "$W/gridlock.cpp" | awk '
    /^  void draw\(const View &v, float dt, GLuint fb, int pw, int ph, float scale\)/ { on = 1; next }
    on && /^    front\.paint\(/ { exit }
    on && /^  }/ { exit }
    on { if ($0 ~ /^    [A-Za-z_][A-Za-z_.:0-9]*\(/) { n = $1; sub(/\(.*/, "", n); print "    lap(\"" n "\");" } print }' > "$B/scene.new"
  grep -q 'R.render' "$B/scene.new" || { echo "Game::draw was not found in $W/gridlock.cpp"; exit 1; }
  tr -d '\r' < "$W/gridlock.cpp" | sed -n 's/^static const char \*\([A-Z_0-9]*\) = R"GLSL(.*/X(\1)/p' > "$B/names.new"
  cmp -s "$B/scene.new" "$B/scene.inc" || cp "$B/scene.new" "$B/scene.inc"
  cmp -s "$B/names.new" "$B/glsl_names.inc" || cp "$B/names.new" "$B/glsl_names.inc"
  old() { local t="$1" f; shift; [ -f "$t" ] || return 0; for f in "$@"; do [ "$f" -nt "$t" ] && return 0; done; return 1; }
  if old "$B/screenless.o" "$T/screenless.cpp" "$W/windows/platform.cpp" "$W/windows/platform.h" "$W/windows/gl_functions.inc"; then
    clang++ $F -DCAPTURE_PLATFORM="\"$(w "$W")/windows/platform.cpp\"" -DCAPTURE_GL_LIST="\"$(w "$W")/windows/gl_functions.inc\"" -c "$(w "$T")/screenless.cpp" -o "$(w "$B")/screenless.o" || exit 1
  fi
  if old "$B/capture.o" "$T/capture.cpp" "$W/gridlock.cpp" "$W/windows/platform.h" "$W/windows/gl_names.h" "$B/scene.inc" "$B/glsl_names.inc"; then
    echo "building ..."; t0=$SECONDS; X=
    grep -q glDrawArraysInstanced "$W/windows/gl_functions.inc" && X=-DCAPTURE_ARRAYS_INSTANCED
    touch "$B/begun"
    clang++ $F $X -I "$(w "$B")" -DCAPTURE_GAME="\"$(w "$W")/gridlock.cpp\"" -c "$(w "$T")/capture.cpp" -o "$(w "$B")/capture.o" || exit 1
    touch -r "$B/begun" "$B/capture.o"  # a change made while it was compiling is not in it
    echo "built in $((SECONDS - t0)) s"
  fi
  if old "$E" "$B/capture.o" "$B/screenless.o"; then
    clang++ --target=x86_64-w64-windows-gnu -static -mconsole -Wl,--stack,16777216 "$(w "$B")/capture.o" "$(w "$B")/screenless.o" -o "$(w "$E")" \
      -lopengl32 -lgdi32 -lgdiplus -luser32 -lole32 -lwinmm -lavrt -luuid -ldwmapi -lpsapi || exit 1
  fi
fi
[ $RUN = 1 ] || { echo "$E is ready"; exit 0; }
[ -n "$EXE" ] && E="$(cd "$(dirname "$EXE")" && pwd)/$(basename "$EXE")"
[ -x "$E" ] || { echo "$E is missing, build it first"; exit 1; }
O="$(cd "$O" && pwd)"; S="$(cd "$(dirname "$S")" && pwd)/$(basename "$S")"
cd "$B" || exit 1
echo "== $(date '+%d %b %H:%M:%S') $(git -C "$W" log -1 --format='%h %s' 2>/dev/null | cut -c1-90)$(git -C "$W" diff --quiet HEAD -- gridlock.cpp 2>/dev/null || echo ' + changes') : ${REST[*]}" | tee -a "$O/log.txt"
"$E" -s "$(w "$S")" -o "$(w "$O")" "${REST[@]}" 2>&1 | tee -a "$O/log.txt"
R=${PIPESTATUS[0]}
echo "pictures and times.csv in $(w "$O")"
exit $R
