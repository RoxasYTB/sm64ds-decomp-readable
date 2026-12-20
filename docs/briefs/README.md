# The naming phase (phase 2 of [PLAN.md](../../PLAN.md))

This is a record of how the first naming pass was split and run. It is done. The
names it gave have since been converted to the current convention by
`tools/readable/convention.py`, and the files have moved again, so the paths and
example names below are the ones of that time. Every rename it made is in
`symbols/renames/N1.tsv` to `N10.tsv`, with its evidence.

## Split

The tree was cut into ten shares that were named at the same time, each on its
own branch `names/Nk`. `tools/readable/owners.py` computes the split instead of
writing it down: source files by path, symbols by the `units.txt` range that holds
their address in their module, symbols that no source builds yet (ROM gap bytes)
by module, and headers by the share that owns most of the files including them
(ties to the lower share, headers nobody includes to N10). `owners.py --check`
prints it, `owners.py Nk --files` lists one share, and `owners.py --which PATH` or
`--which MODULE ADDR` gives the owner of anything. With `SM64DS_OWNER=Nk` set,
`tools/readable/rename.py` refuses to rename anything outside that share.

Counts are those at the start of the phase.

| share | scope | files, symbols (placeholders) |
|---|---|---|
| N1 | ov007, the `dScDSMT_c` scene: `src/unnamed/ov007/` (312 one-function files `func_ov007_*` and one data file) and the ov007 gap data, moved to `src/game/dsmt/` | 346, 857 (850) |
| N2 | the player: `src/game/player/d_a_ply_methods.cpp` (21,576 lines), the player headers, the ov002 gap data (state tables, animation tables, constants) | 3, 2,147 (1,208) |
| N3 | actors that are not `d_a_obj_*` (enemies, bosses, NPCs, items: 126 files), their headers, the gap data of the actor overlays where most files were N3's | 283, 6,331 (1,609) |
| N4 | object actors `d_a_obj_*` (149 files), their headers, the gap data of the actor overlays where most files were N4's | 306, 3,825 (821) |
| N5 | `src/game/stages/`, `src/runtime/filesystem/`, the gap data of ov000, ov003 and the stage overlays (ov008-ov059, ov075: over 6,000 per-level `data_` names) | 89, 6,676 (6,057) |
| N6 | `src/ui/menus/`, `src/ui/hud/`, the ov001 (HUD) gap data; `unit<addr>.cpp` files renamed after the class or screen they hold | 49, 550 (337) |
| N7 | `src/minigames/` (45 files), the ov004-ov006 gap data; `unit<addr>` files renamed `d_mg_<name>` | 129, 5,824 (1,481) |
| N8 | the game engine (`src/engine/` animation, collision, graph, heap, link, model, oam, particle, path, save, sound, view) and `src/runtime/` apart from `filesystem/` | 150, 2,136 (584) |
| N9 | NitroSDK (`src/engine/` card, cp, cp15, ctrdg, dgt, fs, fx, gx, isd, mb, mi, os, pxi, snd, spi, wbt, wm), `src/lib/` (MSL, C++ runtime), the ITCM/DTCM gap data | 146, 963 (204) |
| N10 | the files directly in `src/` (about 165), `src/unnamed/arm9/` (90 one-function files), the new `src/system/`, the shared headers, the main-module gap data (over 900 items) | 306, 2,088 (1,208) |

Overlays share addresses: `0x020ad660` is a different symbol in ov000, ov002, ov003,
ov004 and ov007. A rename is keyed by module and address, never by address alone.

## Rules

Every placeholder got a real name: `func_*`, `FUN_*`, `data_*`, `Unk*`,
`unk_XX`/`pad`/`mUnk*` fields, and `unit<addr>` and `func_*` file names. A name the
evidence contradicted (a community label on another class's bytes, an "Unknown"
that was known by then) was fixed too, with the reason in the ledger. Where the
evidence was weak a plain descriptive name (`UpdateShadowScale`) was preferred to a
guess; where there was none the placeholder stayed and was reported. A wrong name
is worse than a placeholder.

Class names stored in the ROM as RTTI (`_ZTS`/`_ZTI` symbols: `daPly_c`,
`dScDSMT_c`, `ActorBase`, `dActor_c`, `dEnemy_c`) are never renamed, only their
members; `rename.py` refuses them. Files left `src/unnamed/` as soon as they held a
named function. The layout rules enforced it: L2 unique file stems, L3 no named
file in `src/unnamed/`, L4 all the member files of a class in one folder, L7 actor
and stage files named `d_*`. Code, types, sizes and declaration order did not
change in this phase, only names and comments. (The comments were removed from
`src/` and `include/` later.)

Evidence, best first:

1. ROM strings: RTTI class names, debug names, file names in `extracted/`.
2. SDK names (NitroSDK, MSL) spelled exactly as Nintendo and Metrowerks spell them,
   following pret's pokeplatinum and pokeheartgold for NitroSDK.
3. The co-op project's comments, read-only. It named many player fields, HUD
   globals and main-module globals (`data_0209f498` is the ControllerInput array,
   `data_020a1154` the link player input records).
4. Behaviour: what the code does, what calls it and what it calls. Calls into SDK
   functions that already had names (GX, G2, OS, FS) say what a function draws,
   loads or waits for.

Per share, the starting points were: for N1, the `dScDSMT_c` RTTI and its nested
`graphCallback_c`, the scene being settled first because it drives every other name;
for N2, `data_ov002_0211013c`, the St_Walk state record, with the other state records
next to it, named after Super Mario 64's states (Walk, Jump, Swim, Ledge-grab...);
for N3 and N4, the actor debug name table and the `ActorBase` vtable order (a
placeholder in a known slot takes the slot's name: Behavior, Render, OnHit...); for N5,
the ov000 file table, which maps file ids to ROM paths, and per-level names by level
and kind (`sBobLevelObjects`, `sWfCameraPaths`), generated by script; for N6, the EAD
debug names (TITLE, METER) and the message ids the functions load; for N7, the scene
RTTI names (MG_CUP, MG_SLOT1, MG_SLOT3, MG_AMIDA, MG_MCARLO, MG_FLOWER) and the
in-game minigame names (Wanted!, Bob-omb Squad, Sort or 'Splode); for N9, the
CodeWarrior runtime names (`__va_arg`, `__cvt_fp2unsigned`).

The naming convention of the time was PascalCase member functions, `Subsystem_Verb`
free functions, `g`/`s`/`m` + PascalCase for globals, statics and members, `St_<Name>`
for player states, and `mUnk<offset>` as a last resort. The current convention is in
the README.

## Workflow

Each share had its own worktree (`tools/readable/worktree.sh Nk`, which creates
`~/Projets/sm64ds-decomp-readable-Nk`) and worked in batches of dozens of renames:

```
tools/readable/rename.py ov002 0x020cb474 StWalkEnd --why "end of St_Walk: ..."
tools/readable/rename.py --ident unk_1c mSwimTimer --files include/daFoo_c.h src/game/actors/d_a_foo.cpp
tools/readable/rename.py --move src/unnamed/ov007/func_ov007_020ad660.cpp src/game/dsmt/d_s_dsmt.cpp
tools/readable/rename.py --batch rows.tsv    # MODULE ADDR NEW WHY | ident OLD NEW WHY | move SRC DST; all rows or none
~/Projets/sm64ds-video-next/tools/slot.sh ./build.sh check
```

`rename.py` refuses a new name that already exists as a symbol or as a word in
code (comments do not count). A member name shared by many classes (`Render`) needs
`--files`; a missing or wrong file makes the compile fail, because the new name is
always fresh. `build.sh check` is the incremental build: object cache, link, ROM, the
retail SHA-1, and a guard against a function silently falling back to ROM bytes. It
took about 1.5 minutes with nothing to recompile and about 4 after a rename in
`daPly_c.h`, which 215 files include. `slot.sh` queues heavy jobs on the machine,
one build at a time.

Each green batch was one signed commit, `Nk: <what was named>`, after checking that
`git status --short src/data` was empty (the build fills `src/data/arm9` with ROM
bytes while it runs) and that no ROM, extraction or build output was tracked.
A rename wanted in another share went into `docs/briefs/handoff/Nk.tsv` (owner, tab,
batch row) and was applied by the integrator once the owner was done.

## Integration

One integrator, a person or an agent, merged the branches serially and in any order:

```
git merge -S --no-ff names/Nk
# on a conflict in file F, keep the side of F's owner (owners.py --which F), then
# replay every ledger on F; replaying is idempotent
git checkout --theirs F     # or --ours, whichever side is F's owner
for l in symbols/renames/*.tsv; do tools/readable/rename.py --replay "$l" --files F; done
git add F
cut -f4 symbols/renames/*.tsv | sort | uniq -d                     # one name from two shares: must be empty
~/Projets/sm64ds-video-next/tools/slot.sh ./build.sh matching      # full gate, must PASS
git ls-files | grep -iE '\.nds|extracted|build/'                   # must print nothing
git push origin main
```

The other branches then merged main before their next batch.

Later lots (N11, N14 to N17, C1, then the R series) worked on the whole tree with
the same tools and gates. Their ledgers are in `symbols/renames/` too.
