#!/bin/bash
# runs.sh [sha]: what GitHub's machines say about a commit ("play" is the suite, two "build", "start" is the app in Android). A second word: also what they noted
S=$(git rev-parse "${1:-HEAD}"); R=repos/$(git remote get-url origin | sed 's/\.git$//; s#.*[:/]\([^/]*/[^/]*\)$#\1#' | tr 'A-Z' 'a-z')
gh api "$R/commits/$S/check-runs?per_page=50" --jq '.check_runs[] | [.id,.name,.status,.conclusion,.started_at,.completed_at] | @tsv' 2>&1 | head
[ -z "$2" ] || for id in $(gh api "$R/commits/$S/check-runs?per_page=50" --jq '.check_runs[].id'); do gh api "$R/check-runs/$id/annotations?per_page=60" --jq '.[] | [.annotation_level,.message] | @tsv' 2>&1 | grep -v '/9j/\|Node.js 20' | cut -c1-900; done
