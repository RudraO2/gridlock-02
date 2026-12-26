#!/bin/bash
# commit.sh "message" [files]: checks exactly what is staged (not the working tree), commits it with the owner's identity and pushes it to the branch one is on. Never to main,
# and a branch side/... stays on this machine until it has been joined (tools/dev/side.sh).
cd "$(git rev-parse --show-toplevel)" || exit 1
. tools/dev/env.sh; M="$1"; shift; [ $# -gt 0 ] && git add "$@"
case "$BR" in main|HEAD) echo "not on $BR"; exit 1;; esac
mkdir -p work; rm -rf work/idx; git checkout-index -a --prefix=work/idx/; ln -s "$PWD/.toolchain" work/idx/.toolchain
(cd work/idx && bash tools/check.sh) > work/check.log 2>&1 & p=$!
if git diff --cached --name-only | grep -q '^gridlock.cpp$'; then
  python3 tools/shaders/glsl_check.py work/idx/gridlock.cpp | grep -v '^ok' | tail -3
  n=$(grep -c $'[^\r]$' work/idx/gridlock.cpp); [ "$n" = 0 ] || { echo "$n lines without CR"; exit 1; }
fi
wait $p; grep -q "syntax ok" work/check.log || { echo "CHECK FAILED"; grep error work/check.log | head; exit 1; }
git diff --cached --stat | tail -6
git commit -q -m "$M" || exit 1; git log --format='%h %s' -1 | cut -c1-110
case "$BR" in side/*) ;; *) for i in 1 2 3 4; do git push -q origin "HEAD:$BR" && break; sleep $((2**i)); done;; esac
git status --short | head
