#!/bin/bash
# p.sh FROM TO [file]: numbered lines of g.txt (my worktree's game without carriage returns)
awk -v a="$1" -v b="$2" 'NR>=a && NR<=b { print NR": "$0 } NR>b { exit }' "${3:-g.txt}"
