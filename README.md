# Super Mario 64 DS, readable decompilation

A fork of the Super Mario 64 DS decompilation that you can read: real names
instead of `func_ov002_020c1e44` (no function is named after its address any
more), named states and constants instead of bare
numbers, files in folders named after what they do, and no RAM address written
in the source. The linker places everything.

It still builds the European ROM byte for byte. It also builds a second,
relocatable ROM for mods, where code can grow without breaking the game.

Based on [tangosdev/sm64ds-decomp](https://github.com/tangosdev/sm64ds-decomp)
@ `d26f276` (MIT). See [NOTICE.md](NOTICE.md) and [CREDITS.md](CREDITS.md).
No ROM and no Nintendo assets are in this repository.

- [Two targets, one source tree](#two-targets-one-source-tree)
- [Build](#build)
- [The numbers](#the-numbers)
- [What was rewritten, with examples](#what-was-rewritten-with-examples)
- [Shiftable: what it means and what it caught](#shiftable-what-it-means-and-what-it-caught)
- [Duplicated code](#duplicated-code)
- [For video makers](#for-video-makers)
- [Showing this in a video](#showing-this-in-a-video)
- [AI-assisted, not vibe coded](#ai-assisted-not-vibe-coded)

## Two targets, one source tree

| Target | What it is | Check |
|---|---|---|
| `matching` | the European ROM, byte for byte | SHA-1 of the built `.nds` = retail |
| `mod` | the same objects, linked by position: relative pins, overlays at retail + D | boots and plays; with nothing changed, the retail SHA-1 |
| `shift` | the `mod` link with 0x40 bytes inserted in main and in every overlay | boots and plays: nothing may assume a retail address |

Every rename has to keep `matching` byte-identical, and `shift` has to keep
booting. The first proves nothing changed. The second proves the code no longer
depends on where it sits in memory.

## Build

You need, none of it in git:

- your own EU dump at the repo root, `Super Mario 64 DS (Europe) (En,Fr,De,Es,It).nds`
  (SHA-1 `1367529f2cb23e76ef295cb1727333ae8f0a6cd7`);
- the toolchain in `tools/mwccarm/` and `tools/bin/` (dsd 0.11.0), see [notes/setup-mwccarm.md](notes/setup-mwccarm.md);
- Wine (the compiler must run under Wine: wibo changes some `switch` codegen);
- your own ARM7 BIOS dump, for the cartridge's secure-area CRC.

```sh
python tools/unpack.py "Super Mario 64 DS (Europe) (En,Fr,De,Es,It).nds"
tools/bin/dsd.exe rom extract -r "Super Mario 64 DS (Europe) (En,Fr,De,Es,It).nds" -o extracted/dsd
cp local.env.example local.env      # Wine, Python, ARM7 BIOS paths (git-ignored)
./build.sh matching                 # full gate, ~20 min cold
# ... SHA-1 1367529f2cb23e76ef295cb1727333ae8f0a6cd7 PASS (retail EU)
./build.sh check                    # incremental, for renames and moves
./build.sh mod                      # build/sm64ds-mod.nds, the relocatable ROM
./build.sh shift                    # build/sm64ds-shift.nds, and the list of what still assumes an address
```

## The numbers

Measured by [tools/readable/stats.py](tools/readable/stats.py) against the
upstream commit this fork started from. It reads both trees from git, so anyone
gets the same numbers from the same commits. The raw data is in
[docs/stats/stats.json](docs/stats/stats.json), and the script's docstring says
exactly what each line counts.

An address in a comment is counted the same way on both sides: 8 hex digits in
main RAM or ITCM, with or without `0x`, not part of a name, and never
`0x02000000` itself or a value after `&`, which are masks.

A magic number is a numeric literal in a function body that the reader has to
decode. Not counted, on both sides alike: 0, 1 and -1; a shift count
(`x >> 12`); a power-of-two factor, divisor or modulus (`n * 4`, `i / 2`); a
vector or matrix component index 0 to 3 (`v[2]`); and the numbers inside a unit
macro of [include/units.h](include/units.h), which write a value in its unit:
`FX32_CONST(2.5)` is 2.5 units of the 20.12 fixed point (upstream wrote the
encoded `0x2800`), `DEG(90)` a quarter turn of the 16-bit binary angle (`0x4000`),
`GX_RGB(31, 16, 0)` a BGR555 colour by channel (`0x21f`). They are counted apart
in `stats.json` (`trivial_literals_in_function_bodies`), so the definition can be
checked.

Some numbers are data, not names waiting to be found: a pixel position used
once, a step of a tuning curve, a row of a local table. They may stay written
out when the line carries a comment that says what the number is
(`if (min >= 100) { /* the display tops out at 99:59.99 */`), or when they sit
in a local table (`T t[] = { ... }`). Those are not counted as magic numbers
either, but they are not hidden: the table below gives their number on its own
line, and `stats.json` splits them (`data_literals_in_function_bodies`:
`commented_line`, `local_table`). Upstream had 39 of them; the rest were written
in N16, each comment by hand next to its number.

Address-named data symbols (`data_...`) are either renamed after their use, with
the evidence in `symbols/renames/*.tsv`, or, for the labels the extraction had
put inside an object a source file defines and that nothing references, removed
([notes/n16-dead-interior-labels.md](notes/n16-dead-interior-labels.md)); the
table counts the removed ones on their own line.

An address literal is a 7-8 digit hex number in the code that points into RAM,
TCM, the shared area, I/O or VRAM. A named definition outside main RAM is not
counted: a register or VRAM `#define` (`REG_GXSTAT`), and the flag bits and
fixed-point distances that only look like I/O addresses (`DCC_TOUCH`,
`0x04000000`) once they have a name. A named RAM address would still count,
because RAM moves and only a link symbol follows it; there is none left. A
negative literal is never an address.

![Names](docs/stats/names.png)

![Constants](docs/stats/constants.png)

![Addresses](docs/stats/addresses.png)

![Files and lines](docs/stats/files-and-lines.png)

<!-- stats.py:begin (generated by tools/readable/stats.py --readme, do not edit by hand) -->

Upstream `tangosdev/sm64ds-decomp@d26f276` against this tree at `47e24b5` (2026-12-19).

| | upstream | this fork | change |
|---|---:|---:|---:|
| Functions with a real name | 10,161 | 11,393 | +1,232 (+12%) |
| Functions still named after their address (`func_`) | 1,240 | 0 | -1,240 (-100%) |
| Data symbols with a real name | 6,876 | 17,853 | +10,977 (+160%) |
| Data symbols still named after their address (`data_`) | 13,107 | 0 | -13,107 (-100%) |
| Address-named data labels removed (inside a source object, nothing references them) | 0 | 2,130 | +2,130 |
| Distinct `func_` names spelled in the source | 1,237 | 0 | -1,237 (-100%) |
| Distinct `data_` names spelled in the source | 5,726 | 0 | -5,726 (-100%) |
| Identifiers that embed an address | 6,985 | 0 | -6,985 (-100%) |
| Unknown members (`unk_...`) | 158 | 0 | -158 (-100%) |
| Enums | 562 | 744 | +182 (+32%) |
| Named constants (numeric `#define`s, enumerators, `const`s) | 4,119 | 18,858 | +14,739 (+358%) |
| Magic numbers in function bodies (trivial literals and commented data apart, see above) | 40,480 | 0 | -40,480 (-100%) |
| Numbers left as data on purpose (on a commented line, or in a local table) | 134 | 2,181 | +2,047 (+1528%) |
| Address literals in the code (RAM, TCM, I/O, VRAM; named hardware definitions apart) | 167 | 0 | -167 (-100%) |
| Address-like numbers in comments | 5,920 | 0 | -5,920 (-100%) |
| Absolute pins in the mod link's linker script | 2,814 | 0 | -2,814 (-100%) |
| Files in `src/unnamed/` | 403 | 0 | -403 (-100%) |
| Lines of C/C++ code (`src/`, `include/`, asm blocks apart) | 286,641 | 303,320 | +16,679 (+6%) |
| Comment-only lines | 65,801 | 64,552 | -1,249 (-2%) |
| All lines, blank ones included | 393,992 | 411,426 | +17,434 (+4%) |

- 12,332 symbol renames, 444 file moves and 264 member renames are in the ledgers (`symbols/renames/*.tsv`), each with its evidence.
- 1,260 functions and 11,011 data symbols have a new name at the same address.
- 7,286 identifiers of the upstream source are gone and 22,055 are new; 126 type names are new.
- `src/unnamed/` is empty: 154 of its files went to a folder named after what they do and are still the same file to git (50% similar or more); the others changed more than that on the way.
- Code lines go up where an enum or a named constant is added, and comment lines go down where an address comment is removed: the line count is not the goal.

Duplicated code, in the 11,389 functions of the retail modules (words that hold a call or a pointer blanked; functions under 16 bytes left out):

| | groups | functions | bytes that repeat | of which written code |
|---|---:|---:|---:|---:|
| Identical | 134 | 420 | 19,332 | 400 functions, 18,784 bytes |
| Same code, other addresses | 316 | 1,581 | 77,500 | 1,025 functions, 42,764 bytes |
| Near-identical (same length, 90%+ of words) | 194 | 586 | 48,496 | 367 functions, 30,384 bytes |

The largest groups of written code (destructors and static initialisers left out):

| kind | copies | bytes each | functions |
|---|---:|---:|---|
| identical | 81 | 40 | `daObjFloatBoard_c::Render`, `daObjGuragura_c::Render`, `daObjUkiyuka_c::Render` and 78 more |
| other addresses | 41 | 68 | `daObjPushblock_c::CleanupResources`, `daObjTatefuda_c::CleanupResources`, `daObjCannonShutter_c::CleanupResources` and 38 more |
| other addresses | 16 | 96 | `GXS_LoadBG3Char`, `GX_LoadBG3Char`, `GXS_LoadBG2Char` and 13 more |
| near-identical | 18 | 80 | `daPropeller_Heyho_Fire_c::SetState`, `daMoray_c::SetState`, `daObj_volcanoCannon_c::ChangeState` and 15 more |
| other addresses | 17 | 72 | `daObjFloatBoard_c::UpdateModelMatrix`, `daObjClockHuriko_c::UpdateModelTransform`, `daObjClock_c::UpdateModelTransform` and 14 more |
| other addresses | 2 | 1048 | `dBgCh_Actr::UpdateContinuous`, `dBgCh_Actr::UpdateContinuousExceptSlot0` |
| other addresses | 2 | 1020 | `Message::LayoutLine`, `Message::LayoutLineVS` |
| other addresses | 21 | 48 | `daObjBlockL_c_classInit_BK_FUTA`, `daObjBlockL_c_classInit_BLOCK_LL`, `daObjBlockL_c_classInit_SW_BLOCK_L` and 18 more |
| other addresses | 13 | 80 | `dScMgSound_c::Pop12_Update`, `dScMgSound_c::Pop11_Update`, `dScMgSound_c::Pop10_Update` and 10 more |
| near-identical | 2 | 956 | `SPLDraw_Child_DirectionalBillboard`, `SPLDraw_DirectionalBillboard` |
| other addresses | 27 | 36 | `daFeather_c::CleanupResources`, `daObjKinokoTag_c::CleanupResources`, `daSCoin_c::CleanupResources` and 24 more |
| other addresses | 46 | 20 | `daPly_c::StartEndingFly`, `daPly_c::StartWalk`, `daPly_c::StartOpeningWakeUp` and 43 more |

<!-- stats.py:end -->

How to count again:

```sh
python3 tools/readable/stats.py --readme     # docs/stats/stats.json and the block above
```

The charts are drawn by the same Remotion components as the progress bars in
the videos (a still per section, from `stats.json`). Only the PNGs are in this
repository.

## What was rewritten, with examples

Nothing below changes a byte of the ROM. The point is that you can read a
function and know what it does without looking anything up.

### The file select: states with names

Upstream, the menu's state machine was a switch on bare numbers, and the comment
had to say what each number meant:

```cpp
/* Slot `arg` was tapped: in main state 0 it hands arg + 3 to
 * func_ov007_020aec94; in 3 it becomes the selected slot, in 2 the target; ... */
void func_ov007_020b6134(int arg){
    Ov007Work *w = gMenuWork;
    switch (w->states[1]->currentState) {
    case 0:
        func_ov007_020aec94(arg + 3);
        break;
    case 3:
        w->selectedSlot = arg;
        break;
    case 7: {
        int v = w->selectedSlot;
```

Now (`src/game/dsmt/file_select/FileSelect_OnSlotTapped.cpp`):

```cpp
void FileSelect_OnSlotTapped(int slot){
    Ov007Work *work = gMenuWork;
    switch (work->states[STATES_STEP]->currentState) {
    case FILE_ACTION_BUTTONS:
        Menu_Choose(slot + MENU_CHOICE_FILE_A);
        break;
    case FILE_RECORDS_PICK:
        work->selectedSlot = slot;
        break;
    case FILE_COPY_PICK: {
        int source = work->selectedSlot;
```

Why it is better: `case 7` only means something if you know the table of
states. `case FILE_COPY_PICK` says it. The `+ 3` was the first file's menu
choice, so it is now `MENU_CHOICE_FILE_A`. The whole `ov007` overlay moved from
313 files called `func_ov007_<address>` to `src/game/dsmt/` (menu, title,
file select, pickers, 2D and 3D layers).

### The player: states and characters

Upstream, a state change passed a data symbol named after its address:

```cpp
    if (param1 == 0) {
        if (this->IsWallAhead(0x3c, 0x78))
            this->ChangeState(data_ov002_021103ac);
    } else {
        if (this->IsWallAhead(0x64, 0x96)) {
            this->mHorzSpeed = -0x12000;
            this->ChangeState(data_ov002_021101b4);
```

Now (`src/game/player/d_a_ply_methods.cpp`, `daPly_c::TryEnterWallSlide`):

```cpp
    if (param1 == PLAYER_CHAR_MARIO) {
        if (this->IsWallAhead(0x3c, 0x78))
            this->ChangeState(St_WallSlide);
    } else {
        if (this->IsWallAhead(0x64, 0x96)) {
            this->mHorzSpeed = -0x12000;
            this->ChangeState(St_Fall);
```

Why it is better: you can see that only Mario can wall slide, and that the
others bounce back and fall. Each state is a record of three member functions
(`St_WallSlide = {&daPly_c::St_WallSlide_Init, &daPly_c::St_WallSlide_Main, 0}`),
so from a state's name you find its code. Animations got the same treatment:
`SetAnim(0x43, 0x40000000, ...)` is now `SetAnim(PLAYER_ANIM_SLPBK, PLAYER_ANIM_FLAG_ONCE, ...)`.

### Actors: files named after the asset they load

Upstream:

```cpp
extern AnimFile data_ov032_02113a50;            /* swim anim 0x297 */
extern AnimFile data_ov032_02113a48;            /* bite anim 0x296 */
...
    mAnmModel.SetAnim((BCA_File *)data_ov032_02113a50.filePtr, 0, 0x1000, 0);
```

Now:

```cpp
extern AnimFile gBakubakuSwimAnimationFile;
extern AnimFile gBakubakuAttackAnimationFile;
...
    mAnmModel.SetAnim((BCA_File *)gBakubakuSwimAnimationFile.filePtr, 0, 0x1000, 0);
...
AnimFile gBakubakuSwimAnimationFile(ASSET_BAKUBAKU_SWIM_BCA);
```

Why it is better: the name comes from the game's own file table (file 0x297
is `bakubaku`'s swim animation), so the comment is not needed any more and
cannot go out of date.

### The overlay loader: link symbols instead of addresses

Upstream, `FS_LoadOverlay` checked an overlay against a written-out address and
against the first function of one overlay:

```c
/* Only its address is used: 0x020aa420, where the overlay region starts
 * (ov000 loads there too). */
extern void CapIconMgr_DispatchVs(void);
...
    if (!(ram >= (unsigned int)CapIconMgr_DispatchVs &&
          (sum = ram + info.header.ram_size, sum + info.header.bss_size <= 0x214eaa0u)))
        OS_Terminate();
```

Now (`src/FS_LoadOverlay.c`):

```c
/* The lcf: the end of main's .bss, where the overlay region starts (ov000 and
 * ov001 load there). */
extern char ARM9_BSS_END[];
/* The lcf: where the main arena starts, past main and every overlay. */
extern void SDK_MAIN_ARENA_LO(void);
...
    if (!(ram >= (unsigned int)ARM9_BSS_END &&
          (sum = ram + info.header.ram_size, sum + info.header.bss_size <= (unsigned int)SDK_MAIN_ARENA_LO)))
        OS_Terminate();
```

Why it is better: the same bytes in the retail ROM, but the bounds now follow
the layout. With the old code, a mod that made main or ov001 bigger stopped in
`OS_Terminate` the first time it loaded an overlay. This is one of the bugs the
shift test found (below).

## Shiftable: what it means and what it caught

A matching decomp only has to be right at one place in memory. Its linker
script pins 2,814 symbols to their retail address (684 since N16 removed the
2,130 interior labels nothing references), and upstream some code and
data still held retail addresses as numbers. Change one function's size and
everything after it moves, but the pins and the numbers do not: the game
crashes, often far from the change. The `mod` link makes every pin relative.

`./build.sh shift` checks this on every merge. It inserts 0x40 bytes in main's
code and data and in every overlay, links again and lists what did not follow:

- absolute pins in the linker script: **2,814 before, 0 now** (all relative);
- address words in the built image: **46,783 moved, 0 kept their retail
  value**;
- address literals left in the source (`tools/modbuild/srcaddr.py` lists them);
- relocations that could point into more than one overlay: **0 ambiguous**;
- pointers between overlays that move apart: **2 at risk, 0 broken**. Both are
  link symbols, `OV075_BSS_END` and `OV100_TEXT_START`, the bounds of the heap
  between ov075 and ov100. The linker defines them, so they are right in every
  layout.

It found four real bugs, all invisible in a matching build:

1. `ACTOR_SPAWN_TABLE`: the CANNON entry was bound to ov006 instead of ov098.
   The shifted ROM crashed on entering the castle grounds. 233 such ambiguous
   relocations now name their real overlay.
2. The level table entry 10 pointed into ov045's profile instead of ov018's:
   wrong as soon as the two overlays move apart.
3. `FS_LoadOverlay` bounded the overlay region by ov001's first function (the
   example above).
4. ov030's RTTI base pointer to ov022 (`daObjHmMaruta_c`) had no relocation, so
   it kept its retail value when ov022 moved.

## Duplicated code

`stats.py` also cuts the retail code at each function and compares the
instructions, with the words that hold a call or a pointer blanked. This is a
report only: the matching build has to reproduce the ROM, duplicates included.
For a mod, these are the places where one shared function would do.

![Duplicated code](docs/stats/duplicated-code.png)

- "Identical": the same instructions and the same call and data targets.
- "Same code, other addresses": the same instructions, but each copy calls its
  own functions or reads its own data. One function with a parameter would do.
- "Near-identical": the same length and at least 90% of the words equal.

Most of the copies are small actor methods (`Render`, `CleanupResources`,
`UpdateModelMatrix`) that each overlay carries for its own class. A few are
large: `dBgCh_Actr::UpdateContinuous` and `UpdateContinuousExceptSlot0` (1,048
bytes each), `Message::LayoutLine` and `LayoutLineVS` (1,020 bytes each). The
full list, biggest first, is in `stats.json` (`duplicates.top_written_groups`).

## For video makers

Where to look:

| What | Where |
|---|---|
| Mario, Luigi, Wario and Yoshi: every state (`St_Walk`, `St_Jump`, `St_WallSlide`...) and their code | [src/game/player/d_a_ply_methods.cpp](src/game/player/d_a_ply_methods.cpp), the class in [include/daPly_c.h](include/daPly_c.h) |
| Which overlay each level loads, and its actor banks | `sLevelOverlayIds`, `sLevelActorBanks` in [src/game/stages/d_s_stage_methods.cpp](src/game/stages/d_s_stage_methods.cpp) |
| Entrances, exits, doors and paths in a level (the warps) | `LoadEntranceObjects`, `LoadExitObjects`, `LoadDoorObjects` in [src/game/stages/LevelObjects.cpp](src/game/stages/LevelObjects.cpp), the format in [include/LVL_Overlay.h](include/LVL_Overlay.h) |
| Changing area inside a level | `ChangeArea` in [src/game/stages/d_s_stage_methods.cpp](src/game/stages/d_s_stage_methods.cpp) |
| The title screen, file select and menus | [src/game/dsmt/](src/game/dsmt/) (`menu/`, `title/`, `file_select/`) |
| Enemies and objects, one file per actor | [src/game/actors/](src/game/actors/) (`d_a_obj_*` are objects) |
| Minigames | [src/minigames/](src/minigames/) |

How to read a function:

- A class's methods are `Class::Method`. Actor classes end in `_c` (`daPly_c`
  is the player, `daObjFloatBoard_c` a floating board).
- A state is a record `{Init, Main, Cleanup}`. `ChangeState(St_X)` runs the
  current state's `Cleanup` (it can refuse the change), then `St_X_Init`.
  `daPly_c::Behavior` runs the current state's `Main` every frame.
- Speeds and positions are fixed point: `0x1000` is 1.0, so `0x3000` is 3.0.
  Angles are 16-bit: `0x4000` is 90 degrees.
- Every function has a name. A data symbol still in the form `data_<address>`
  is one nobody has named yet. The address is where it sits in the retail ROM.

## Showing this in a video

You can show this code on screen, read it and explain it. Please credit this
repository with a link (https://github.com/RoxasYTB/sm64ds-decomp-readable)
and the decompilation it is built on
(https://github.com/tangosdev/sm64ds-decomp). A line in the description is
enough. It matters: it is how people find the work and the people behind it.

## AI-assisted, not vibe coded

I designed the logic and the algorithms: how the code is named and organised,
the relocatable link, the shift test and what it checks, what these statistics
measure. I steered an AI to go faster on the repetitive part: thousands of
renames, each one with its evidence in the ledger. The gates decide, not the
AI: a change that breaks the matching SHA-1 or the shift test does not get in.

## Renaming

`tools/readable/rename.py` renames a symbol by module and address everywhere it is
spelled (symbols, config, sources, C++ mangling), moves files, and keeps a ledger of
every rename with its evidence. `tools/readable/owners.py` splits the tree between the
naming briefs in [docs/briefs/](docs/briefs/). The plan is in [PLAN.md](PLAN.md).

## Credits

The decompilation this fork is built on is by tangosdev and the people listed in
[CREDITS.md](CREDITS.md). What this fork adds and how it relates to upstream is
in [NOTICE.md](NOTICE.md). MIT, see [LICENSE](LICENSE). Not affiliated with or
endorsed by Nintendo.
