#!/bin/bash
# Pictures of the game on a machine without a graphics card, drawn by the processor. Once before: tools/cloud/setup.sh
#   bash tools/cloud/see.sh [-b] [-n NAME] [-c FILE] [switches of the capture tool]     e.g.  -k turtle,midtown   -f   -z 844x475   -g other.cpp
#   -b  build again (after a change of the C++ code; the first run builds by itself)     -n  folder below work/cloud/pics, default "now"
#   -c  build this gridlock.cpp instead, kept under the name given with -n
# A change of shader texts needs no build: the texts are always read from gridlock.cpp (or from the file after -g).
# Places: devtools/capture/shots.txt on the branch gfx-speed, whose capture tool is used as it is, but for its time limit and the number of pictures it averages.
# The times say nothing about a graphics card. Sharp edges can differ a little too: this renderer is another one. Signs use one typeface only.
set -e; cd "$(dirname "$0")/../.."; R="$PWD"; W="$R/work/cloud"; T="$W/tool"; NAME=now; BUILD=; G=; SRC="$R"; REST=(); mkdir -p "$T"
while [ $# -gt 0 ]; do case "$1" in
  -b) BUILD=1 ;; -n) NAME="$2"; shift ;; -c) SRC="$2"; shift ;; -g) G="$(realpath "$2")"; shift ;; *) REST+=("$1") ;; esac; shift; done
if [ ! -f "$T/capture.cpp" ]; then
  git rev-parse -q --verify origin/gfx-speed >/dev/null || git fetch -q origin gfx-speed:refs/remotes/origin/gfx-speed
  for f in capture.cpp screenless.cpp shots.txt; do git show "origin/gfx-speed:devtools/capture/$f" > "$T/$f"; done
  sed -i 's/capLimits(std::min(limit, 90.0), 1500)/capLimits(limit, 9000)/; s/frames = 60;/frames = 1;/; s/i < 12; i++/i < 5; i++/; s/if (i < 6) R.lastEye/if (i < 4) R.lastEye/' "$T/capture.cpp"
fi
if [ "$SRC" != "$R" ]; then mkdir -p "$W/src-$NAME"; cp "$SRC" "$W/src-$NAME/gridlock.cpp"; ln -sfn "$R/windows" "$W/src-$NAME/windows"; SRC="$W/src-$NAME"; B="$W/build-$NAME"; else B="$W/build"; fi
[ -n "$G" ] || G="$SRC/gridlock.cpp"
if [ -n "$BUILD" ] || [ ! -f "$B/capture.exe" ]; then
  mkdir -p "$B"; export PATH="$(ls -d "$R"/.toolchain/llvm-mingw*/bin):$PATH"; F="--target=x86_64-w64-windows-gnu -std=c++17 -O1 -march=x86-64-v3 -w"; X=
  tr -d '\r' < "$SRC/gridlock.cpp" | awk '/^  void draw\(const View &v, float dt, GLuint fb, int pw, int ph, float scale\)/ { on = 1; next } on && /^    front\.paint\(/ { exit } on && /^  }/ { exit }
    on { if ($0 ~ /^    [A-Za-z_][A-Za-z_.:0-9]*\(/) { n = $1; sub(/\(.*/, "", n); print "    lap(\"" n "\");" } print }' > "$B/scene.inc"
  tr -d '\r' < "$SRC/gridlock.cpp" | sed -n 's/^static const char \*\([A-Z_0-9]*\) = R"GLSL(.*/X(\1)/p' > "$B/glsl_names.inc"
  if grep -q glDrawArraysInstanced windows/gl_functions.inc; then X=-DCAPTURE_ARRAYS_INSTANCED; fi
  clang++ $F -DCAPTURE_PLATFORM="\"$R/windows/platform.cpp\"" -DCAPTURE_GL_LIST="\"$R/windows/gl_functions.inc\"" -c "$T/screenless.cpp" -o "$B/screenless.o" & p=$!
  clang++ $F $X -I "$B" -DCAPTURE_GAME="\"$SRC/gridlock.cpp\"" -c "$T/capture.cpp" -o "$B/capture.o"; wait $p
  clang++ --target=x86_64-w64-windows-gnu -static -mconsole -Wl,--stack,16777216 "$B/capture.o" "$B/screenless.o" -o "$B/capture.exe" -lopengl32 -lgdi32 -lgdiplus -luser32 -lole32 -lwinmm -lavrt -luuid -ldwmapi -lpsapi
fi
[ ${#REST[@]} -gt 0 ] || { echo "built $B/capture.exe"; exit 0; }
pgrep -f 'Xvfb :9 ' >/dev/null || { Xvfb :9 -screen 0 1700x1000x24 >/dev/null 2>&1 & sleep 1; }
O="$W/pics/$NAME"; mkdir -p "$O"; cd "$B"
env -i PATH="$PATH" HOME="$W" WINEPREFIX="$W/wine" DISPLAY=:9 WINEDEBUG=-all LP_NUM_THREADS="${LP:-$(nproc)}" /usr/lib/wine/wine64 capture.exe -s "Z:$T/shots.txt" -o "Z:$O" -g "Z:$G" -t 900 "${REST[@]}" 2>&1 | grep -v '^    \['
echo "pictures in $O"
