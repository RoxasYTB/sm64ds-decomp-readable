#!/bin/bash
# MWCCARM_LAUNCHER for the matching build: runs one tool under Wine with its output
# in temp files instead of the caller's pipes. Wine starts its daemons (rpcss,
# explorer, services) from whichever process needs them first; they inherit that
# process's fds, and a daemon holding the build's stdout pipe makes the build wait
# forever on a compile that has already exited.
out=$(mktemp); err=$(mktemp)
"${SM64DS_WINE:-wine}" "$@" >"$out" 2>"$err" </dev/null
rc=$?
cat "$out"; cat "$err" >&2
rm -f "$out" "$err"
exit $rc
