# . tools/dev/env.sh : commits carry the owner's identity as the history has it (AGENTS.md, rule 3), whatever is configured on this machine. BR: the branch one is on
GIT_AUTHOR_NAME=$(git log -1 --format=%an origin/main 2>/dev/null || git log -1 --format=%an)
GIT_AUTHOR_EMAIL=$(git log -1 --format=%ae origin/main 2>/dev/null || git log -1 --format=%ae)
GIT_COMMITTER_NAME=$GIT_AUTHOR_NAME GIT_COMMITTER_EMAIL=$GIT_AUTHOR_EMAIL BR=$(git rev-parse --abbrev-ref HEAD)
export GIT_AUTHOR_NAME GIT_AUTHOR_EMAIL GIT_COMMITTER_NAME GIT_COMMITTER_EMAIL BR
