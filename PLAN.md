# PLAN: a readable, moddable Super Mario 64 DS decompilation

## How this project is made

This project is **AI-assisted, not vibe-coded**. The maintainer designs the
logic and the algorithms (the two-target build, the relocatable link, the
naming rules, what gets renamed and why) and steers every phase. AI agents
speed up the mechanical part: renaming thousands of placeholders, typing
struct fields, writing comments from evidence, and running the byte checks.
No change is accepted on an agent's word. Every change has to keep the
`matching` ROM byte-identical to the retail cartridge, and the build checks
that, not the agent.

## Goal

One source tree, two targets:

| Target | Output | Contract |
|---|---|---|
| `matching` | the EU ROM | SHA-1 `1367529f2cb23e76ef295cb1727333ae8f0a6cd7`, byte for byte. Every phase is verified against it. |
| `mod` | a ROM for modders, emulators and ports | relocatable link (code can grow), Thumb for cold code, link-time addresses. Must boot and play; no byte contract. |

Readability rules: real names, types, structs, enums, comments. No raw RAM
address in code or comments. Addresses are resolved by the linker.

---

## 0. Where we start (step 0, done)

- Seeded from tangosdev/sm64ds-decomp @ `d26f276` (MIT), see [NOTICE.md](NOTICE.md).
- **Matching build verified**: see "Step 0 result" at the end of this file.

### What step 0 found about the toolchain

1. **wibo is not byte-transparent.** Compiled under wibo (x86_64 or i686),
   mwccarm b56 lowers some `switch` statements with a different pivot.
   Three functions in the tree come out wrong (`GX_SetBankForSubBG`,
   `__pformatter` in `cstd4.cpp`, `daPly_c::func_ov002_020cb474`), and
   `GX_SetBankForSubBG` even grows by 4 bytes. Under Wine they are exact.
   The object cache (`build/objcache`) does not key on the launcher, so one
   wibo build poisons later Wine builds. Rule: **`matching` compiles under
   Wine only**, and wiping `build/` is part of switching launchers. (The
   co-op build uses wibo for `mods/` only. Those files are not byte-checked,
   so it is not affected. But its `d_a_ply_methods.cpp` and the SDK printf
   are among the affected switches, so a co-op build that recompiles them
   with wibo differs from retail there.)
   Wine has its own trap: the daemons it starts on demand (rpcss, explorer,
   services) inherit the stdout pipe of the compile that started them, and the
   build then waits forever on a compile that has exited. Two builds hung that
   way. `tools/readable/wine-launch.sh` runs each tool with its output in temp
   files, which fixes it.
2. **The dsd ROM packager drops two container facts**, so the upstream build
   gives the right modules but a different `.nds` (107 bytes differ: the
   overlay-table "signed" flag of all 103 overlays, the secure-area CRC and
   the header CRC). `tools/readable/romfix.py` puts them back: it copies the
   `signed` flags from the extraction and passes the user's own ARM7 BIOS to
   `dsd rom build` (`SM64DS_ARM7_BIOS`) so the secure-area CRC can be
   computed. With both, the `.nds` SHA-1 equals retail.
3. **The upstream ROM gate depends on its build fleet.** `rombuild.py` stock
   checks its intact-TU control against a fleet-wide ROM SHA-256
   (`d1506e90…`) that no single machine reproduces. The fork also accepts a
   control ROM that is byte-identical to the retail dump. That is a stronger
   proof than the fleet's.

### Inventory (tools/readable/inventory.py, comments stripped)

Symbols (`config/arm9/**/symbols.txt`, 106 modules):

| kind | named | placeholder (`func_`/`data_`/`Unk`, mangled too) |
|---|---:|---:|
| functions | 10,151 | **1,250** (764 plain C, 229 mangled free functions, 257 class members) |
| data | 4,373 | **10,702** |
| bss | 2,499 | **2,409** |

The ~650 figure people quote for unnamed functions counts plain `func_` only.
Once mangled C++ (`_Z19func_ov007_…`, `daPly_c::func_ov002_…`) is counted
too, it is 1,250. By module: main 615, ov007 432, ov002 138, itcm 12, the
rest 53.

Placeholders by owning source (address inside that file's delinks range):

| group | unnamed functions | placeholder data/bss |
|---|---:|---:|
| src/unnamed/ov007 (DSMT scene, `dScDSMT_c`) | 328 | 461 |
| src/engine (game engine: collision, model, anim, particle, sound, heap, save, oam, path, view) | 212 | 105 |
| src/engine (NitroSDK/libs: os, fx, gx, card, fs, mi, spi, wm, wbt, mb, snd…) | 158 | 203 |
| src/unnamed/arm9 | 145 | 68 |
| src/ui/menus | 103 | 142 |
| src/game/player (`daPly_c`) | 99 | 1,013 |
| src/ (root, core main) | 77 | 156 |
| src/game/actors | 73 | 1,919 |
| src/runtime/actor | 34 | 40 |
| src/game/stages (map data tables) | 17 | 3,880 |
| src/runtime/filesystem (file id tables) | 0 | 2,058 |
| src/minigames | 0 | 710 |
| src/ui/hud, lib, runtime/* | 4 | 103 |
| no source yet (the data not decompiled) | 0 | 2,253 |

Uses in code (occurrences / unique names):

| placeholder | occurrences | unique |
|---|---:|---:|
| `data_XXXXXXXX` | 21,496 | 5,724 |
| `func_XXXXXXXX` | 6,950 | 1,237 |
| `pad_*` | 984 | 471 |
| `unk*` | 472 | 149 |
| `field_*` / `m_XX` | 408 | 36 |

**Hard-coded addresses.** The "~20,000 hard-coded addresses" are almost all
*names that are addresses*: the 21.5k `data_0209f498`-style and 7k
`func_…` uses above. Those are already resolved at link time (dsd turns
`symbols.txt` into linker definitions), but they read like raw RAM. Real
numeric address literals in code are few:

| class | count | what to do |
|---|---:|---|
| MMIO `0x04xxxxxx` | 215 | 125 are the defines in `nitro/hw/registers.h` (already named). ~90 raw uses remain (asm, `(int *)0x04000040`, IRQ base); some are float or flag constants in hand asm, not addresses |
| shared area `0x027fxxxx` | 14 | SDK `HW_*` names (`OSi_DoBoot.c`, boot code) |
| TCM `0x01ff8000`/`0x023c0000` | 11 | `HW_ITCM`/`HW_DTCM` link symbols (`_start.c`) |
| exact symbol address in code | 6 | e.g. `(fn_t *)0x2086b60` in `__call_static_initializers` → `__ctor_start`-style link symbol |
| main/overlay, no symbol | 3 | check by hand |
| not an address (fx32 `0x02000000`, flags) | 82 | leave, or name as fx32 constants |
| addresses in **comments** | 5,445 | rewrite as symbol names (`at 0x0203c538` → `Heap::Deallocate`) |

The co-op's relocatable build also patches 6 raw boot words after linking
(arena start `0x0214eaa0` in `OS_GetInitArenaLo`/`FS_LoadOverlay`, ITCM arena
start, ctor table, IRQ handler, ITCM base). In this tree those become link
symbols, so both targets get them from the linker and none is patched.

**Untyped structs.** 309 of 662 headers still have placeholder members:
477 `u8 pad_xx[n]` / `unk` arrays covering **~36 KB** of struct space, plus
~10 raw `(u8 *)p + 0x…` offset views in code.

**Data not decompiled (18.1%)**: 3,602 of 19,902 data addresses, 153 KB
(121 KB `.data`, 22 KB `.bss`, 7 KB `.rodata`). By module: ov006
(minigames) 1,104 items / 33 KB, main 927 / 57 KB, ov002 327 / 10 KB, then
long tails (ov075, ov064, ov065…). The biggest single items:
`gDebugLevelSelectArrowNcg` (8 KB), ov099 BSS buffers, `SDK_OVERLAY_DIGEST`,
`gArctanTable`, `ACTOR_SPAWN_TABLE`, `ACTOR_DEBUG_NAMES`. 1,380 of them already
have names.

**What the existing metadata gives us**

- `config/arm9/**/symbols.txt`: name, kind, size, address for every symbol
  (the single source of truth; dsd writes the linker definitions from it).
- `config/arm9/**/delinks.txt`: which source file owns which address range.
  This is how a symbol gets an owner and a chunk.
- `config/arm9/**/relocs.txt`: every pointer in the ROM, keyed by address.
  Renames do not touch it.
- `config/tu_manifest.d/**.json`: per-TU symbol lists and proofs. They **name
  symbols**, so a rename has to update them.
- `symbols/verified.tsv` (2,179 verified names), `actor_renames.tsv` (12k rows
  of rename history), `profile_reconstruction_*` (actor profile ↔ class),
  `actor_debug_names.tsv` (the game's own actor debug names, 392),
  `config/rom-name-glossary.json` (EAD RTTI names).
- Tools already there: `tools/names.py` (address ↔ name), `cpp_rename.py`,
  `class_rename.py`, `check_rename_ledger.py`, `rtti_symbols.py`.

**How addresses are handled today.** Sources use `extern` declarations with
the symbol name. dsd generates `build/arm9.lcf`, where every symbol that no
object defines becomes an absolute `name = 0x0209f498;` line (~2,900 such
pins), and `. = 0x…` paddings keep each object at its retail address. ROM
bytes that are not decompiled come from `dsd delink` gap objects. So the
source has no address, but the *link* is absolute. That is why the co-op
needed `relative_pins.py` before code could move.

---

## 1. Naming convention

Compatible with what the decomp already does well; co-op names where the
co-op already knows what a thing is.

| Thing | Rule | Examples |
|---|---|---|
| Classes with RTTI | **never renamed**: `_ZTS` strings are ROM bytes | `daPly_c`, `dScStage_c`, `dBgW_Kc` |
| Classes without RTTI | `PascalCase`, EAD style if a sibling exists | `Ov007Figure` → `DsmtFigure` |
| NitroSDK / MSL / runtime | the SDK's own spelling (pret, NitroSDK) | `GX_SetBankForSubBG`, `OS_GetInitArenaLo`, `REG_VRAMCNT_C` |
| Member functions | `PascalCase` verb, keep the class's style | `InitResources`, `Behavior`, `St_Walk_Main` |
| Free functions | `Subsystem_Verb` or a class member if it takes `this` | `Camera_UpdateTarget` |
| Globals | `g` + PascalCase | `gCurrentSublevel`, `gControllerInput` |
| File statics | `s` + PascalCase | `sPrevTurnInput` |
| Members | `m` + PascalCase (2,521 already) | `mPos`, `mDeathTableID` |
| Const tables | `g`/`s` + PascalCase + `Table`; ROM-sanctioned SCREAMING names stay | `gArctanTable`, `ACTOR_SPAWN_TABLE` |
| Enums | `enum PascalCase { PREFIX_NAME }` | `enum PlayerState { PLAYER_ST_WALK }` |
| Unknown but typed | `mUnk<offset>` only as a last resort, with the offset in the name | `mUnk2C` |
| Player states | `daPly_c::State` objects named after the handler | `data_ov002_0211013c` → `sStateWalk` (co-op: St_Walk) |
| Files | `srcpath.py` domains; `func_XXXX.cpp` files renamed to their content | `src/unnamed/ov007/func_ov007_020ad660.cpp` → `src/ui/dsmt/layer_slot.cpp` |

Evidence for a name, best first: ROM strings (RTTI, debug names, actor
debug table), NitroSDK/pret, the co-op's comments and code
(`~/Projets/sm64ds-coop/mods`, `include/coop.h`), callers and behavior,
community references (CREDITS.md). Each rename records its evidence in one
line in `symbols/readable_renames.tsv` (`module addr old new evidence`).

**Hazard: overlays share addresses.** `0x020ad660` is a different function
in ov000, ov002, ov003, ov004 and ov007. Renames are keyed by
(module, address), never by address or file name alone.

---

## 2. Phases

Each phase ends with the same verification unless it says otherwise:

```sh
./build.sh matching      # Wine launcher, prints the .nds SHA-1
# PASS = 1367529f2cb23e76ef295cb1727333ae8f0a6cd7
```

### Phase 1: tooling (serial, before any naming)

1. `build.sh matching` (exists after step 0) plus `build.sh check` = incremental build + SHA-1.
2. Key `build/objcache` on the launcher too, or refuse to build if the
   launcher is not Wine (removes the wibo trap).
3. `tools/readable/rename.py MODULE ADDR NEW_NAME [--why EVIDENCE]`: one
   rename applied everywhere (`symbols.txt`, `src/`, `include/`, TU
   manifests, `nearmiss/`, `symbols/*.tsv`), mangling handled for C++
   (`_ZN7daPly_c19func_ov002_020cb474Ev` → `_ZN7daPly_c9StWalkEndEv`),
   appended to `symbols/readable_renames.tsv`. A batch mode reads a TSV.
4. `tools/readable/inventory.py` (exists): the progress metric. Each phase
   reports before/after numbers.
5. A fast check for agents: compile what changed, link, package, SHA-1,
   without the upstream analysis passes (they take most of the 20 min).
   The full `build.sh matching` stays the merge gate.
6. `tools/readable/addr_comments.py`: rewrites `0x0203c538` in comments to
   the symbol name when it is an exact symbol (module-aware), lists the rest.

Verification: matching SHA-1; `rename.py` round trip (rename and back gives
an identical tree).

### Phase 2: naming chunks (parallel)

Briefs are in section 3. Each chunk owns a set of files: it names the
symbols *defined* in its files and lets `rename.py` rewrite their uses
everywhere. Because the symbols are disjoint, two chunks never rename the
same thing. Conflicts are only textual (two renames on the same line) and a
rebase settles them.

Workflow per chunk: own git worktree and branch, `rename.py` batches, the
build check after each batch, one signed commit per batch. Merge in a queue:
rebase, matching check, fast-forward. Heavy builds go through
`~/Projets/sm64ds-video-next/tools/slot.sh`, one at a time, so with 6
agents the build queue sets the pace. Agents batch 50-200 renames per build.

### Phase 3: types and structs (parallel, after phase 2 for the same files)

Replace `pad_`/`unk` members with typed fields, add enums for states and
flags, `const` and real pointer types. Unlike renames, **type changes can
change codegen**, so each batch is smaller. Briefs T1-T4 in section 3.

### Phase 4: addresses out of the source (serial, small)

MMIO raw uses → `REG_*` names. Shared-area and TCM literals → `HW_*`
defines or link symbols. Boot literals (arena start, ctor table, IRQ handler,
ITCM base) → link symbols that the lcf defines. In `matching` they get their
retail values, so the bytes stay the same; in `mod` they move with the code.
Then the address comments (phase 1 tool, then by hand).

### Phase 5: the remaining 18% of data

Decompile the 3,602 data items into typed C in their owning TUs, verified by
`romdata_check` (byte-exact data) and the matching SHA-1. Big binary assets
(particle archive, NCG) stay as build-time placeholders filled from the
user's ROM (`cartridge_resources.py`), never committed.

### Phase 6: the `mod` target

1. **Relocatable link.** Port the co-op's pipeline into this tree as a build
   profile instead of a co-op tool: `tools/modbuild/` = `fast_mod_build.py`'s
   padded reference link, `relative_pins.py` (each absolute pin becomes
   `name = . - 0xN;` after the object that holds it), the relocatable link,
   the uniform overlay shift (every overlay moves by the same D because main
   holds pointers into address ranges that several overlays share, e.g. the
   actor spawn table), and the ITCM/arena checks. The boot-word patching goes
   away after phase 4. The two false relocations the co-op found (texture
   bytes in the SPA particle file at `from:0x0207c834`/`0x0207c888`) get
   removed from `relocs.txt`. That changes no matching bytes, so it can go
   upstream-style into the shared config.
2. **Thumb for cold code.** mwccarm takes `-thumb` per file (the co-op's
   `COOP_THUMB` already builds 525 of 1,142 objects as Thumb). The policy
   goes in a file (`config/mod/thumb.txt`: `+src/game/` allowed, hot dirs
   kept ARM). What breaks and how it is handled:
   - *Interworking*: `-interworking` is already on and the ARM946E-S is
     ARMv5TE: `bl` becomes `blx` at link time, and `bx`/`blx reg` handles
     vtables and function pointers, as long as the linker sees the target as
     a Thumb `STT_FUNC`. Function addresses written as numbers would break,
     and phase 4 removes them.
   - *Hand-written asm* (107 byte-exact asm functions, `asm` blocks): stays
     ARM. Files with `asm`/`#pragma thumb` are excluded automatically.
   - *Hot paths and ITCM*: stay ARM (math, matrices, collision, IRQ, SDK).
     Main RAM has a 16-bit bus, so Thumb cold code is smaller *and* often
     fetches faster; ITCM code stays ARM.
   - *Overlays*: no special case. The `.ctor` tables and the overlay
     static-init pointers are relocations, so the linker sets the Thumb bit.
   - *Pins inside Thumb text* are wrong (offsets change). The co-op refuses
     those today; after phases 2-4 there should be none left.
3. **Optimisations**: `-O4,s` on cold code, more hot code in ITCM (the co-op
   measured the budget: ~700 B free today), dead-strip unused SDK code in the
   mod link, build parallelism (compile is parallel; the link is serial, and
   the co-op's speculative overlay-shift link already overlaps two links).
   For ports and emulators: link-time addresses make every global findable
   by name (map file), which is what a PC port or a cheat/trainer needs.

**Keeping `matching` untouched while `mod` differs.** The source has no
`#ifdef MOD` by default. The targets differ only in build inputs:
different profile config (`build/rombuild-config/{stock,mod}`), per-file
flags from a policy file (Thumb, `-O4,s`), a different lcf (relative pins,
no paddings), and link symbols that get different values. Mod-only code
(new features) lives in `mods/`-style directories that `matching` does not
enroll. The rule that keeps this honest: every merge runs `matching`; `mod`
runs a boot smoke test (melonDS headless in Claude's own lab boxes, never
the user's melonDS).

Verification for phase 6: matching SHA-1 unchanged; mod ROM boots to the
title screen, enters a level, saves; the co-op lab sweep (15 levels) passes;
size report (bytes freed by Thumb, D of the overlay shift).

### Phase 7: the co-op on top

Rebase `~/Projets/sm64ds-coop` on this tree: its `patches/decomp.patch`
disappears (the relocatable link and the reloc fixes are here), its `mods/`
use the readable names (the co-op uses 1,015 distinct `data_`/`func_` names
today), and its build becomes `build.sh mod` plus its own `mods/`.

---

## 3. Briefs for parallel agents

Each brief is self-contained. Common rules for all of them:

- Work in your own worktree: `git -C ~/Projets/sm64ds-decomp-readable worktree add ../sdr-<chunk> -b names/<chunk>`.
- Toolchain: Wine launcher only (`./build.sh matching` sets it). Never wibo
  for verification. Heavy builds through `~/Projets/sm64ds-video-next/tools/slot.sh`.
- Rename with `tools/readable/rename.py` (module + address), never with a
  blind sed. Record evidence in `symbols/readable_renames.tsv`.
- Never rename a class that has RTTI (`_ZTS…` in symbols.txt). Never change
  a type in a naming chunk.
- Stay in your files: rename only symbols whose home (delinks range) is in
  your files, plus the members of your classes.
- Verification, after every batch: `./build.sh matching` must print
  `SHA-1 1367529f2cb23e76ef295cb1727333ae8f0a6cd7 PASS`. Commit signed
  (`git commit -S`), no AI co-author line. Report the inventory before/after:
  `python tools/readable/inventory.py --json out.json`.
- Done = no `func_`/`data_` left that your files define, or a list of the
  ones you could not name and why.

**N1 - DSMT scene (ov007).** Files: `src/unnamed/ov007/` (313 files),
`include/` headers of `dScDSMT_c` and the `Ov007*` classes. 328 functions,
461 data. Also move the files out of `unnamed/` to `src/ui/dsmt/` (paths in
`delinks.txt`, no byte change). Evidence: the touch-screen title and menu
behavior, `mods/d_s_dsmt.cpp` in the co-op.

**N2 - Player (`daPly_c`, ov002).** Files: `src/game/player/`,
`include/daPly_c.h`. 99 functions, 1,013 data (state objects, tables).
Evidence: the co-op knows this best (`mods/d_a_ply_methods.cpp`,
`mods/extra/coop_*.cpp`, comments like `data_ov002_0211013c /* St_Walk */`).
State objects take their handler's name.

**N3 - Actors A-M** and **N4 - Actors N-Z.** Files: `src/game/actors/d_a_[a-m]*`
and `[n-z]*` + their headers. 73 functions, 1,919 data between them (state
tables, profile data, model/anim file ids). Evidence: actor debug names
(`symbols/actor_debug_names.tsv`), profiles (`symbols/profile_reconstruction_*`),
`symbols/overlay_actors.md`.

**N5 - Stages and file ids.** Files: `src/game/stages/` (3,880 data, mostly
per-level map tables), `src/runtime/filesystem/` (2,058 file-id entries).
Names come from the level and file names (`extracted/dsd/files` paths, the
level list). Mostly mechanical, so a script with a review is better than by
hand.

**N6 - UI.** Files: `src/ui/menus/`, `src/ui/hud/`. 105 functions, 209 data.
Evidence: the co-op's menu work (`menu_edit/`, `mods/d_meter.cpp`, `d_map.cpp`).

**N7 - Minigames.** Files: `src/minigames/`. 710 data. Minigame names are in
the profile table (`MG_*`).

**N8 - Game engine.** Files: `src/engine/{collision,model,animation,particle,sound,heap,save,oam,path,view,graph}`
and `src/runtime/actor/`. 246 functions, 145 data.

**N9 - NitroSDK and libs.** Files: `src/engine/{os,fx,gx,card,fs,mi,spi,pxi,wm,wbt,mb,cp,cp15,ctrdg,snd,isd,dgt,link}`,
`src/lib/`. 159 functions, 229 data. Names come from pret (pokediamond,
pokeheartgold NitroSDK) and NitroSDK headers. Almost no judgment needed.

**N10 - Core main.** Files: `src/*.c|cpp` (root), `src/unnamed/arm9/`. 222
functions, 224 data. Move files out of `unnamed/` as they get names.

**N11 - Address comments** (after phase 1's tool): all of `src/` and
`include/`, comments only. 5,445 addresses → symbol names; what cannot be
resolved gets a short description instead. Any chunk can run it on its own
files; N11 sweeps up at the end.

**T1-T4 - Struct typing** (phase 3, after the N chunk of the same files):
T1 player + `dActor_c` family headers, T2 actors, T3 engine/collision
headers, T4 UI and minigames. 477 pad/unk arrays, ~36 KB. Smaller batches
(one class per build), because a type can change codegen.

**D1-D3 - Data** (phase 5): D1 ov006 minigames (1,104 items), D2 main (927),
D3 ov002 and the long tail. Byte-exact data checks plus the SHA-1.

---

## 4. Effort (rough)

Measured: a cold `matching` build is 20 minutes on this machine under
`slot.sh` (6 cores, nice 19; see "Step 0 result"). The incremental time is
measured in phase 1, and the fast check (phase 1, item 5) is what makes
agent batches affordable. Renames only recompile the files that use the symbol, but a
rename in a widely included header recompiles most of the tree.

| Phase | Agent time | Calendar (6 agents, one build slot) | User time |
|---|---|---|---|
| 1 tooling | 1-2 days | 1-2 days (serial) | review rename.py |
| 2 naming N1-N10 | ~12-18 agent-days | 4-6 days | spot-check names, ~1 h per chunk |
| N11 comments | 1-2 days | 1 day | - |
| 3 types T1-T4 | 8-15 agent-days | 1-2 weeks | the struct choices that matter to mods |
| 4 addresses | 1-2 days | 1-2 days | - |
| 5 data D1-D3 | 2-4 agent-weeks | 1-2 weeks | low |
| 6 mod target | 4-8 days | 1-2 weeks incl. lab tests | play tests |
| 7 co-op rebase | 2-4 days | 1 week | play tests |

The limit is the single build slot, not the agents: 6 agents share one
build slot. Bigger batches (100+ renames per build) keep it moving.

---

## 5. Video note: "How we made the SM64DS decomp readable and optimised, and you can use it"

Before/after shots that read well on screen:

1. **The same function twice.** A player state from `d_a_ply_methods.cpp`
   with `data_ov002_0211013c`, `func_ov002_020cb474`, `pad_2c[4]` → the same
   code with `sStateWalk`, `daPly_c::StWalkEnd`, `mLandTimer`. Same ROM bytes:
   show the SHA-1 line turning green after the rename.
2. **The 20,000 "addresses".** A heat map of `data_XXXXXXXX` in the tree
   shrinking phase by phase (inventory numbers as a counter).
3. **The wibo trap.** One `switch`, two compilers launched two ways, 4 bytes
   of difference: why "matching" needs a check and not trust.
4. **The 107 bytes.** Modules all green, ROM still different: the overlay
   flag and the secure-area CRC. Satisfying fix, SHA-1 equal.
5. **Relocatable link.** The co-op's 2,900 pins turning from `= 0x0209f498`
   into `= . - 0x14`, then the overlays sliding up by D in a memory map
   animation (3D lab style), and the game booting.
6. **Thumb.** The same function as ARM (4-byte instructions) and Thumb (2-byte),
   bytes freed counted live; then real player models in that space.
7. **"You can use it."** A modder renames nothing, just writes
   `gCurrentSublevel` and `daPly_c::mPos` in a 10-line mod, builds `mod`, and
   it runs on DS and emulator.

Footage: the lab's melonDS replays (1080p, never stretched), Excalidraw
diagrams in motion, code shown as large-font diffs.

---

## 6. Open decisions for the user

1. **How far to rename.** Proposed: all placeholders (`func_`/`data_`/`pad`/
   `unk`), plus upstream names that are wrong. Not proposed: renaming
   RTTI classes (impossible while matching) or restyling names that are
   already good.
2. **Upstream tracking.** After phase 2 this tree no longer merges with
   tangosdev. Proposed: no tracking, port specific fixes by hand.
3. **File moves** (`unnamed/` → real domains): byte-neutral, but they make
   git history harder to follow. Proposed: yes, in the same chunk as the names.
4. **Toolchain in the repo**: keep the upstream ~380 tools (gates, CI for a
   fleet we do not have) or cut down to what `matching`/`mod` need. Proposed:
   cut down in phase 1, keep the rest under `tools/upstream/`.
5. **Public release**: stays private until the video (decided).

---

## Step 0 result

`./build.sh matching` on 2026-12-17, from an empty `build/`, under
`slot.sh` (6 cores, nice 19), Wine launcher, `-j 12`:

```
source-built functions: 11,405  reproducing: 11,405  mismatching: 0
module fidelity: 106/106 exact, 100.000000% of compared bytes
ROM data from source: 7,729 symbol(s) verified, 0 differ
build time 1199 s
SHA-1 1367529f2cb23e76ef295cb1727333ae8f0a6cd7 PASS (retail EU)
```

The 1,199 s (20 min) include the strict stock control (a second link of
the tree with the 447 intact TUs demoted to ROM bytes, ~5 min) and a cold
compile of all 1,142 sources. The control is cached once it has passed.
