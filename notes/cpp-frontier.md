# C and C++: what is left (N17)

How the language of each file was decided is in the README, section "C vs C++".
Every file below builds the retail bytes as it is. Each entry names the function
that changes when the construct is removed, and the first instruction that differs
(retail first, then without the construct).

## `#pragma opt_*` (43, 23 files)

Each pragma was taken out alone, then all of them together; every file below
changes.

| file | function | retail / without |
|---|---|---|
| `src/Message2.cpp` | `Message::DrawLine` | `ldr r1,[pc,#0x1e0]` / `#0x1d8` |
| `src/game/actors/d_a_sound_obj.cpp` | `InitResources` | `push {r4-r6,lr}` / `push {r4-sl,lr}` |
| `src/game/actors/d_a_king_donketu.cpp` | `Behavior` | `ldr r1,[pc,#0x3dc]` / `#0x3d8` |
| `src/game/actors/d_a_moray.cpp` | `StateDenWaitMain` | `push {r4-r7,lr}` / `push {r4-r6,lr}` |
| `src/engine/isd/isdoverlay.cpp` (2) | `_ISDbgLib_UnregistOverlayInfo`, `_ISDbgLib_RegistOverlayInfo` | `sub sp,#0x1c` / `#0x24`; `mov r8,r1` / `mov sb,r1` |
| `src/engine/isd/isdprintf.c` (3) | `ISDi_VFormat`, `ISDi_SoftDoubleMul10` | `mov r7,#5` / `mov r6,#5` |
| `src/engine/oam/OAM.cpp` (3) | `OamAnimation::Init`, `OAM::Render` | `asr r0,r0,#4` / `asr r2,r0,#4` |
| `src/engine/os/OS_Printf.c` (2) | `OS_VSNPrintf` | `str r1,[sp,#0x6c]` / `#0x70` |
| `src/game/stages/d_s_stage_methods.cpp` (4) | `CheckCameraInput`, `RenderNumber` | `ldr r1,[pc,#0x424]` / `#0x414` |
| `src/minigames/d_s_mg_teresa.cpp` | `PaintSquare`, `OnNewRecord` | `sub sp,#0x1c` / `#0x24` |
| `src/minigames/d_s_mg_memory.cpp`, `d_s_mg_memory2.cpp` | `DrawCards` | `mov sl,r0` / `mov sb,r0` |
| `src/minigames/d_s_mg_trampoline.cpp`, `d_s_mg_trampoline2.cpp` | `PaintSquare` | `sub sp,#0x14` / `#0x1c` |
| `src/minigames/d_s_mg_slots.cpp` (2) | `dScMgSlot3_c::Render` | register allocation |
| `src/minigames/d_s_mg_amida.cpp` (2) | `StepWalkers` | `sub sp,#0x64` / `#0x74` |
| `src/minigames/d_s_mg_coin.cpp` | `Bag_Draw` | `ldr r4` / `ldr ip` |
| `src/minigames/d_s_mg_smartball.cpp` (3) | `UpdateScores`, `Render`, `Behavior` | register allocation |
| `src/minigames/d_s_mg_snowball.cpp` (4) | `UpdateSnowball` | `mov r7,sl` / `mov r6,sl` |
| `src/minigames/d_s_mg_pachinko.cpp` (4) | `Ball_DrawAll`, `BobOmb_StateAim`, `BobOmb_StateFlying` | register allocation |
| `src/minigames/d_s_mg_pachinko2.cpp` | `PlotSubBg2Pixels` | `ldr r3` / `ldr r6` |
| `src/minigames/d_s_mg_base.cpp` | `Mg_DrawNumberRotated` | `mov sl,r0` / `mov r7,r3` |
| `src/game/dsmt/g3d/Mesh_ComputeFaceNormals.cpp` (2) | `Mesh_ComputeFaceNormals` | not yet tried |

Gone: `src/Message3.cpp` (`opt_common_subs`).

## `(volatile T *)&x` (3)

- `src/engine/model/ModelComponents.cpp`: without it the loads of `textureId` and
  `textures` swap (`ldr r5,[r7]` / `ldr r5,[r4,#0x18]`); 6 rewrites tried.
- `src/minigames/d_s_mg_pachinko2.cpp` (2): `gTouchInfo[idx].x` gives a 66-line
  diff, a plain index a 32-line one.

## Game files that stay C (22)

mwcc compiles a struct assignment as a block copy (`ldm`/`stm`) in C and member by
member in C++ (only a copy initialisation is a block copy in C++). The ROM has the
block copy in these files, so they were C:

- `src/system/input/ReadTouchPanel.c`
- overlay 7, `src/game/dsmt/`: `g2d/BgLayer_CreateFromFile`, `g2d/Sprite_Create`,
  `g3d/Light_Create`, `g3d/Mesh_Create`, `g3d/MeshMaterial_Create`,
  `g3d/Model_CrossFadeBoneAnim`, `math/VecTween_Update`, `picker/Follower_PullToward`,
  `picker/Picker_BuildGroup`, `picker/Picker_Grab`, `picker/Picker_MeasureAllRestLinks`,
  `picker/Picker_MeasureBlendedLinks`, `picker/Picker_MoveGrab`, `picker/Picker_Reset`,
  `picker/Picker_ResetPoints`, `picker/Picker_Simulate`, `picker/Picker_SnapshotRest`,
  `picker/StrokePath_RemovePoint`, `title/Title_OpeningFigureHook`,
  `title/Title_UpdateZoom`, and `src/ui/menus/dsmt_touch.c`.

The rest of the overlay 7 menu library builds the same bytes in C and in C++: nothing
in the ROM tells them apart, and they are C++ here. That 21 of its files prove C
suggests the whole library was C.

## SDK files that stay C++ (14)

These were C in the SDK but use C++ here (a namespace, `bool`, class-qualified
calls) and need more than a rename: `engine/gx/G2x`, `engine/gx/G3X`,
`engine/snd/SND_Interface`, `SND_Command`, `SND_Alarm`, `SND_Bank`,
`engine/fs/FS_CommandDefault`, `FS_Archive`, `engine/cp15/CP154`, `cstd3`, `cstd4`,
and `system/isd/Isd_TryLockCartridge`, `Isd_UnlockCartridge`,
`engine/card/CARD_PullOut` (calls through `IRQ::`).
