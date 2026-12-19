#!/usr/bin/env bash
# ./build.sh [matching]          the European ROM, then its SHA-1 against retail
# ./build.sh mod [--opt]         the relocatable ROM, build/sm64ds-mod.nds
# ./build.sh shift [KINDS] [--pad N]
#                                the shift test, build/sm64ds-shift.nds: N bytes (0x40)
#                                inserted in KINDS (text,data,ov,ovdata; all by default),
#                                then the list of what did not follow
# ./build.sh check               same as matching (kept for scripts)
#
# Local inputs, never committed: the EU dump at the repo root, tools/mwccarm/,
# tools/bin/dsd.exe, extracted/, an ARM7 BIOS dump. Settings go in local.env
# (see local.env.example): SM64DS_WINE, WINEPREFIX, SM64DS_PYTHON, SM64DS_ARM7_BIOS, JOBS.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")"
[[ -f local.env ]] && source ./local.env

ROM_IN="Super Mario 64 DS (Europe) (En,Fr,De,Es,It).nds"
ROM_SHA1=1367529f2cb23e76ef295cb1727333ae8f0a6cd7
target="${1:-matching}"; shift || true

wine_bin="${SM64DS_WINE:-$(command -v wine || true)}"
py="${SM64DS_PYTHON:-python3}"
[[ -x "${wine_bin}" ]] || { echo "!! no wine: set SM64DS_WINE" >&2; exit 1; }
[[ -f "${ROM_IN}" ]] || { echo "!! the EU dump is not at the repo root" >&2; exit 1; }
[[ -f "${SM64DS_ARM7_BIOS:-}" ]] || echo "!! no SM64DS_ARM7_BIOS: the header CRCs will not match" >&2
export SM64DS_WINE="${wine_bin}" WINEDEBUG=-all PYTHONUNBUFFERED=1
export MWCCARM_LAUNCHER="${PWD}/tools/readable/wine-launch.sh"

# The compiler runs under Wine only: wibo lowers some switch statements differently.
# The cache key does not hold the launcher, so a change of Wine empties the build.
mkdir -p build
if [[ -f build/.wine && "$(cat build/.wine)" != "${wine_bin}" ]]; then
    rm -rf build && mkdir -p build
fi
echo "${wine_bin}" > build/.wine
# Start the Wine server and its services before any compile, detached from every pipe
# (and from fd 9, the machine-wide job lock): a service started by a compile keeps that
# compile's stdout open and the build waits on it forever.
"$(dirname "${wine_bin}")/wineserver" -p60 9>&- 2>/dev/null || true
"${wine_bin}" cmd /c exit </dev/null >/dev/null 2>&1 9>&- || true

t0=$(date +%s)
case "${target}" in
matching|check)
    "${py}" tools/build/make.py "$@"
    sha=$(sha1sum build/sm64ds.nds | cut -d' ' -f1)
    echo "build time $(( $(date +%s) - t0 )) s"
    if [[ "${sha}" != "${ROM_SHA1}" ]]; then
        echo "SHA-1 ${sha} FAIL (retail EU is ${ROM_SHA1})"; exit 1
    fi
    echo "SHA-1 ${sha} PASS (retail EU)"
    ;;
mod|shift)
    kinds=""; pad=(); opt=()
    while (( $# )); do
        case "$1" in
        --opt) opt=(--opt) ;;
        --pad) pad=(--pad "$2"); shift ;;
        *) kinds="$1" ;;
        esac
        shift
    done
    if [[ ${#opt[@]} -gt 0 ]]; then
        "${py}" tools/build/make.py --link-only --mod-opt
    else
        "${py}" tools/build/make.py --link-only
    fi
    if [[ "${target}" == mod ]]; then
        "${py}" tools/modbuild/modbuild.py "${opt[@]}"
        rom=build/sm64ds-mod.nds
    else
        "${py}" tools/modbuild/modbuild.py --shift "${kinds:-text,data,ov,ovdata}" "${pad[@]}"
        "${py}" tools/modbuild/audit.py
        rom=build/sm64ds-shift.nds
    fi
    sha=$(sha1sum "${rom}" | cut -d' ' -f1)
    echo "build time $(( $(date +%s) - t0 )) s"
    echo "SHA-1 ${sha} (${rom})"
    ;;
*)
    echo "usage: $0 matching | mod [--opt] | shift [KINDS] [--pad N]" >&2; exit 2 ;;
esac
