#!/bin/bash
# ab.sh exe places "VAR=x ..." "VAR=y ...": runs one program with several settings within the same minutes, prints GPU, CPU per place side by side
T="$(cd "$(dirname "$0")" && pwd)"; X="$(cd "$(dirname "$1")" && pwd)/$(basename "$1")"; cd "$T/../../.."; P="$2"; shift 2; n=0
for v in "$@"; do n=$((n+1)); env $v bash gfx-speed/devtools/capture/capture.sh gfx-speed -x "$X" -o "$TEMP/ab$n" -k "$P" > "$TEMP/ab$n.txt" 2>&1; done
python -I "$T/ab.py" "$TEMP" $n "$@"
