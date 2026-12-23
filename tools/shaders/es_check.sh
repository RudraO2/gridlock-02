#!/bin/bash
# Every shader as a phone gets it: translated by android/es.cpp, compiled by Mesa's OpenGL ES driver and by the reference compiler (apt install glslang-tools).
#   bash tools/shaders/es_check.sh        a device with every extension, then one with nothing beyond the standard
cd "$(dirname "$0")/../.." || exit 1; LAB_B=1 bash tools/lab/lab.sh || exit 1; bad=0
for bare in "" 1; do
  D=$(mktemp -d); GRIDLOCK_NO_EXT=$bare; [ -n "$bare" ] && export GRIDLOCK_NO_EXT || unset GRIDLOCK_NO_EXT
  LAB_SAY=1 GRIDLOCK_DUMP="$D" LAB_ES=1 LAB_SIZE=64x64 bash tools/lab/lab.sh probe 2>&1 | grep -E "ES 3|failed|error" ; n=0
  sed -i '/GL_EXT_clip_cull_distance/d; s/gl_ClipDistance\[0\]=[^;]*;//' "$D"/*  # the reference compiler does not know this one, the driver above does
  for f in "$D"/*; do o=$(glslangValidator "$f" 2>&1) && n=$((n+1)) || { bad=1; echo "$f"; echo "$o" | grep ERROR | head -4; }; done
  echo "$n of $(ls "$D" | wc -l) shaders ok"; [ $bad = 0 ] && rm -r "$D"
done; [ $bad = 0 ] && echo "all good"; exit $bad
