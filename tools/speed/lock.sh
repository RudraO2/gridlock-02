# source it: take_lock / drop_lock, the same lock as build.sh and capture.sh
A="work/agents"
take_lock() { while ! mkdir "$A/.lock" 2>/dev/null; do sleep 1; done; LOCK_ID=$(stat -c %i "$A/.lock"); trap drop_lock EXIT; }
# rmdir fails while somebody else looks at the folder: try again, but only as long as it is still ours
drop_lock() { local i; for i in $(seq 50); do [ "$(stat -c %i "$A/.lock" 2>/dev/null)" = "$LOCK_ID" ] || break; rmdir "$A/.lock" 2>/dev/null && break; sleep .1; done; trap - EXIT; }
