#!/usr/bin/env bash
# worktree.sh Nk: a git worktree for brief Nk, next to this repo, on branch names/Nk.
#
# Links the local, never-committed inputs (EU dump, tools/mwccarm, tools/bin, extracted/)
# from the main checkout, and seeds build/objcache from it so the first
# `./build.sh check` there only compiles what changed. ~150 MB once built.
set -euo pipefail
brief="${1:?usage: worktree.sh N1..N10}"
main="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
wt="${main}-${brief}"
cd "${main}"
if [[ ! -d "${wt}" ]]; then
    git worktree add "${wt}" -b "names/${brief}" 2>/dev/null || git worktree add "${wt}" "names/${brief}"
fi
ln -sfn "${main}/tools/mwccarm" "${wt}/tools/mwccarm"
ln -sfn "${main}/tools/bin" "${wt}/tools/bin"
ln -sfn "${main}/extracted" "${wt}/extracted"
ln -sfn "${main}/local.env" "${wt}/local.env" 2>/dev/null || true
for f in *.nds; do ln -sfn "${main}/${f}" "${wt}/${f}"; done
if [[ -d build/objcache && ! -d "${wt}/build/objcache" ]]; then
    mkdir -p "${wt}/build" && cp -a build/objcache "${wt}/build/objcache"
fi
[[ -f build/readable-pass.json ]] && cp build/readable-pass.json "${wt}/build/" || true
echo "${wt} (branch names/${brief}); owner: SM64DS_OWNER=${brief}"
