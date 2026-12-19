#!/usr/bin/env bash
# build.sh matching [rombuild args]: the EU ROM, byte for byte, then its SHA-1 check.
#   Full gate: also regenerates the strict stock control the intact-TU gates compare
#   against (a second, ROM-gap build) whenever config/arm9 changed.
# build.sh check [rombuild args]: the incremental check for renames and moves. Same
#   compile (object cache), link and ROM, same SHA-1 gate, without the strict control
#   and the ROM-data measurement; it also refuses a drop in the number of source-built
#   functions since the last `matching` PASS (a missing file falls back to retail
#   bytes and keeps the SHA-1 identical, so the SHA-1 alone cannot see it).
# build.sh mod [--prepared]: the relocatable ROM (PLAN.md phase 6), build/sm64ds-mod.nds.
#   The same compile and objects as `check`, then tools/modbuild/modbuild.py links them
#   by position (relative pins, overlays at retail + D) instead of at retail addresses.
#   With nothing changed, its ROM is the retail one too (the SHA-1 is printed).
# build.sh shift [KINDS] [--pad N] [--prepared]: the shift test, build/sm64ds-shift.nds.
#   Inserts N bytes (default 0x40) where nothing expects them (KINDS: text = main
#   .text after the boot code, data = main .data/.bss, ov = every overlay's .text,
#   ovdata = every overlay's .data/.bss; default all four), links relocatably, and
#   prints what still assumes a fixed address (tools/modbuild/audit.py): absolute
#   pins, source literals, unattributed relocations, and the words that kept their
#   retail value.
#   --prepared reuses the objects of the last build (no rombuild run).
#
# Needs (none of it is in git): the EU dump at the repo root, tools/mwccarm/ and
# tools/bin/ (dsd 0.11.0), extracted/ (tools/unpack.py + dsd rom extract), Wine,
# and your own ARM7 BIOS for the secure-area CRC (tools/readable/romfix.py).
#   SM64DS_WINE      wine binary            (default: wine on PATH)
#   WINEPREFIX       its prefix             (default: Wine's own)
#   SM64DS_PYTHON    python with ndspy, capstone, pyelftools (default: python3)
#   SM64DS_ARM7_BIOS ARM7 BIOS dump, 16 KiB (required for a SHA-1 match)
#   JOBS             parallel compiles      (default: 2 x nproc)
#
# The compiler runs under Wine, never wibo: wibo changes how mwccarm b56 lowers
# some switch statements (PLAN.md, step 0). build/objcache does not key on the
# launcher, so this script wipes build/ when the launcher changes.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")"
# Machine-local settings (the variables above), never committed: see local.env.example.
[[ -f local.env ]] && source ./local.env

RETAIL="Super Mario 64 DS (Europe) (En,Fr,De,Es,It).nds"
RETAIL_SHA1=1367529f2cb23e76ef295cb1727333ae8f0a6cd7
target="${1:-matching}"; shift || true

case "${target}" in
matching|check|mod|shift)
    WINE="${SM64DS_WINE:-$(command -v wine || true)}"
    PY="${SM64DS_PYTHON:-python3}"
    [[ -x "${WINE}" ]] || { echo "!! no wine (set SM64DS_WINE)" >&2; exit 1; }
    [[ -f "${RETAIL}" ]] || { echo "!! no EU dump at the repo root: ${RETAIL}" >&2; exit 1; }
    [[ -f "${SM64DS_ARM7_BIOS:-}" ]] || echo "!! SM64DS_ARM7_BIOS not set: the header CRCs, so the SHA-1, will differ" >&2
    export WINEDEBUG=-all SM64DS_WINE="${WINE}" PYTHONUNBUFFERED=1
    export MWCCARM_LAUNCHER="${PWD}/tools/readable/wine-launch.sh"
    mkdir -p build
    if [[ -f build/.launcher && "$(cat build/.launcher)" != "${WINE}" ]]; then
        echo "launcher changed: wiping build/ (the object cache does not key on it)"
        rm -rf build && mkdir -p build
    fi
    echo "${WINE}" > build/.launcher
    # A build fills src/data/arm9/* with ROM bytes in place and restores them at exit
    # (tools/cartridge_resources.py). A killed build leaves them filled: restore here
    # and on any exit, so ROM data can never be committed.
    restore_placeholders() { git diff --quiet -- src/data/arm9 || git checkout -- src/data/arm9; }
    restore_placeholders
    trap restore_placeholders EXIT
    # 9>&-: slot.sh holds its machine-wide lock on fd 9; a persistent wineserver that inherits it
    # keeps the lock long after this build ends and blocks every other queued job (18/12).
    "$(dirname "${WINE}")/wineserver" -p60 9>&- 2>/dev/null || true
    # Boot the prefix's services now, with no pipe attached. Otherwise the first
    # compiles start them, they inherit that compile's stdout pipe and keep it open,
    # and the build waits forever on a compile that has already exited.
    "${WINE}" cmd /c exit </dev/null >/dev/null 2>&1 9>&- || true
    t0=$(date +%s)
    if [[ "${target}" == mod || "${target}" == shift ]]; then
        kinds=""; pad=(); prepared=0; opt=0
        while (( $# )); do
            case "$1" in
            --prepared) prepared=1 ;;
            --opt) opt=1 ;;
            --pad) pad=(--pad "$2"); shift ;;
            *) kinds="$1" ;;
            esac
            shift
        done
        if (( ! prepared )); then
            mod_opt_flag=(); (( opt )) && mod_opt_flag=(--mod-opt)
            "${PY}" tools/rombuild.py -j "${JOBS:-$(( $(nproc) * 2 ))}" --fast --no-data-check \
                --no-check --no-rom "${mod_opt_flag[@]}"
        fi
        if [[ "${target}" == mod ]]; then
            opt_flag=(); (( opt )) && opt_flag=(--opt)
            "${PY}" tools/modbuild/modbuild.py "${opt_flag[@]}"
            rom=build/sm64ds-mod.nds
        else
            "${PY}" tools/modbuild/modbuild.py --shift "${kinds:-text,data,ov,ovdata}" "${pad[@]}"
            "${PY}" tools/modbuild/audit.py
            rom=build/sm64ds-shift.nds
        fi
        sha=$(sha1sum "${rom}" | cut -d' ' -f1)
        echo "build time $(( $(date +%s) - t0 )) s"
        if [[ "${sha}" == "${RETAIL_SHA1}" ]]; then
            echo "SHA-1 ${sha} (${rom}: identical to retail EU, nothing moved)"
        else
            echo "SHA-1 ${sha} (${rom}: no byte contract, boot it to test it)"
        fi
        exit 0
    fi
    fast=(); [[ "${target}" == check ]] && fast=(--fast --no-data-check)
    rm -f build/sm64ds.nds
    "${PY}" tools/rombuild.py -j "${JOBS:-$(( $(nproc) * 2 ))}" "${fast[@]}" "$@"
    sha=$(sha1sum build/sm64ds.nds | cut -d' ' -f1)
    echo "build time $(( $(date +%s) - t0 )) s"
    if [[ "${sha}" != "${RETAIL_SHA1}" ]]; then
        echo "SHA-1 ${sha} FAIL (retail EU is ${RETAIL_SHA1})"; exit 1
    fi
    "${PY}" tools/readable/passcount.py "${target}" || exit 1
    echo "SHA-1 ${sha} PASS (retail EU)"
    ;;
*)
    echo "usage: $0 matching|check [rombuild args] | mod [--prepared] [--opt] | shift [KINDS] [--pad N] [--prepared]" >&2; exit 2 ;;
esac
