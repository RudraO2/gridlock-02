#!/bin/bash
# Several at once, each in a worktree of its own, on a branch side/<topic> that never leaves this machine. Whoever leads joins what is done, one after the other.
#   side.sh <topic>        in a worktree: starts (or starts again) from the newest state of the common branch; compiler and packages are shared, and the last build of the lab is taken along
#   side.sh join <topic>   on the common branch: takes over its commits one by one, so that the history stays a line. What does not fit is resolved, then: git cherry-pick --continue
set -e; cd "$(git rev-parse --show-toplevel)"; B=ccr-6219c4dc-81r04n; . "$(dirname "$(readlink -f "$0")")/env.sh"
if [ "$1" = join ]; then
  [ "$BR" = "$B" ] || { echo "not on $B"; exit 1; }
  n=$(git rev-list --count --no-merges "HEAD..side/$2"); echo "$n commits of side/$2"; [ "$n" = 0 ] && exit 0
  git cherry-pick --allow-empty "$(git merge-base HEAD "side/$2")..side/$2" && git log --oneline -"$n" | cut -c1-110; exit
fi
[ -n "$1" ] || { sed -n 2,4p "$0"; exit 1; }
[ -z "$(git status --porcelain -uno)" ] || { echo "there is unfinished work here; commit it first"; exit 1; }
git switch -q -C "side/$1" "$B"; mkdir -p work/lab-1
M=$(git worktree list --porcelain | awk '$1=="worktree"{w=$2} $1=="branch" && $2 ~ /'"$B"'$/{print w}')
[ -e .toolchain ] || ln -s "$(readlink -f "$M/.toolchain")" .toolchain
L="$M/work/lab-1"; F="platform.o es.o"
[ -z "$(git -C "$M" status --porcelain -uno)" ] && [ "$L/lab" -nt "$M/gridlock.cpp" ] && [ "$L/lab" -nt "$M/tools/lab/suite.inc" ] && F="$F lab"  # only if it is what one starts from
for f in $F; do cp "$L/$f" work/lab-1/ && touch "work/lab-1/$f"; done
echo "on side/$1 at $(git log -1 --format='%h %s' | cut -c1-90)"
