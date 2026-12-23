# cap.sh <switches>: the shared capture tool for my worktree; the script is read whole first, so that an edit meanwhile does no harm
cd "work/agents"  # folder that holds the worktrees
C=gfx-speed/devtools/capture/capture.sh
bash -c "$(cat $C)" $C gfx-city "$@"
