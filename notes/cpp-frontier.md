# C and C++: what is left (N17)

The README's "C vs C++" section says how the language of each file was decided.
Every file below builds the retail bytes as it is. Each entry names the function
that changes when the construct is removed and the first instruction that differs,
retail first, then without the construct.

## `#pragma opt_*` (43, 23 files)

Each pragma was removed on its own, then all of them together. Every file below
changes either way.

| file | function | retail / without |
|---|---|---|
| `src/menu/message/message_dialog.cpp` | `DialogMessage::draw_line` | `ldr r1,[pc,#0x1e0]` / `#0x1d8` |
| `src/game/actors/trigger/sound_object.cpp` | `daSoundObj_c::init_resources` | `push {r4-r6,lr}` / `push {r4-sl,lr}` |
| `src/game/actors/boss/chief_chilly.cpp` | `daKing_Donketu_c::behavior` | `ldr r1,[pc,#0x3dc]` / `#0x3d8` |
| `src/game/actors/enemy/unagi.cpp` | `daMoray_c::state_den_wait_main` | `push {r4-r7,lr}` / `push {r4-r6,lr}` |
| `src/lib/nitro/isd/isd_overlay_notify.cpp` (2) | `_ISDbgLib_UnregistOverlayInfo`, `_ISDbgLib_RegistOverlayInfo` | `sub sp,#0x1c` / `#0x24`; `mov r8,r1` / `mov sb,r1` |
| `src/lib/nitro/isd/isd_formatted_print.c` (3) | `ISDi_VFormat`, `ISDi_SoftDoubleMul10` | `mov r7,#5` / `mov r6,#5` |
| `src/engine/render/sprite_oam.cpp` (3) | `SpriteAnimation::init`, `g_oam::render` | `asr r0,r0,#4` / `asr r2,r0,#4` |
| `src/lib/nitro/os/os_formatted_print.c` (2) | `OS_VSNPrintf` | `str r1,[sp,#0x6c]` / `#0x70` |
| `src/game/stage/stage_scene.cpp` (4) | `check_camera_input`, `dScStage_c::render_number` | `ldr r1,[pc,#0x424]` / `#0x414` |
| `src/minigame/hide_and_boo_seek.cpp` | `paint_square`, `dScMgTeresa_c::on_new_record` | `sub sp,#0x1c` / `#0x24` |
| `src/minigame/memory_match.cpp`, `memory_master.cpp` | `draw_cards` | `mov sl,r0` / `mov sb,r0` |
| `src/minigame/trampoline_time.cpp`, `trampoline_terror.cpp` | `paint_square` | `sub sp,#0x14` / `#0x1c` |
| `src/minigame/slot_machines.cpp` (2) | `dScMgSlot3_c::render` | register allocation |
| `src/minigame/ghost_leg_lottery.cpp` (2) | `step_walkers` | `sub sp,#0x64` / `#0x74` |
| `src/minigame/coincentration.cpp` | `bag_draw` | `ldr r4` / `ldr ip` |
| `src/minigame/bingo_ball.cpp` (3) | `update_scores`, `dScMgSmartball_c::render`, `dScMgSmartball_c::behavior` | register allocation |
| `src/minigame/snowball_slalom.cpp` (4) | `update_snowball` | `mov r7,sl` / `mov r6,sl` |
| `src/minigame/lakitu_pachinko.cpp` (4) | `ball_draw_all`, `bob_omb_state_aim`, `bob_omb_state_flying` | register allocation |
| `src/minigame/lakitu_pachinko_rematch.cpp` | `plot_sub_bg2_pixels` | `ldr r3` / `ldr r6` |
| `src/minigame/minigame_scene_base.cpp` | `mg_draw_number_rotated` | `mov sl,r0` / `mov r7,r3` |
| `src/menu/gfx3d/mesh_compute_face_normals.cpp` (2) | `mesh_compute_face_normals` | not yet tried |

Removed: the `opt_common_subs` pragma in `src/menu/message/message_versus.cpp`.

## `(volatile T *)&x` (3)

- `src/engine/model/model_parts.cpp`: without it the loads of `texture_id` and
  `textures` swap (`ldr r5,[r7]` / `ldr r5,[r4,#0x18]`); 6 rewrites tried.
- `src/minigame/lakitu_pachinko_rematch.cpp` (2): `g_touch_info[idx].x` gives a
  66-line diff, a plain index a 32-line one.

## Game files that stay C (22)

mwcc compiles a struct assignment as a block copy (`ldm`/`stm`) in C and member by
member in C++ (only a copy initialisation is a block copy in C++). The ROM has the
block copy in these files, so they were C:

- `src/engine/input/touch_sample.c`
- overlay 7, under `src/menu/`: `gfx2d/bg_layer_create_from_file`, `gfx2d/sprite_create`,
  `gfx3d/light_create`, `gfx3d/mesh_create`, `gfx3d/mesh_material_create`,
  `gfx3d/model_cross_fade_bone_anim`, `util/vec_tween_update`, `doodle/follower_pull_toward`,
  `doodle/picker_build_group`, `doodle/picker_grab`, `doodle/picker_measure_all_rest_links`,
  `doodle/picker_measure_blended_links`, `doodle/picker_move_grab`, `doodle/picker_reset`,
  `doodle/picker_reset_points`, `doodle/picker_simulate`, `doodle/picker_snapshot_rest`,
  `doodle/stroke_path_remove_point`, `title/title_opening_figure_hook`,
  `title/title_update_zoom` and `core/menu_touch_input`.

The rest of the overlay 7 menu library builds the same bytes in C and in C++, so the
ROM cannot tell, and those files are C++ here. Since 21 of its files can only be C,
the whole library probably was.

## SDK files that stay C++ (14)

These were C in the SDK, but here they use C++ (a namespace, `bool`, class-qualified
calls) and need more than a rename to go back. Under `src/lib/`: `nitro/gx/gx_2d_effects`,
`nitro/gx/gx_3d_engine`, `nitro/snd/snd_api`, `snd_commands`, `snd_alarms`,
`snd_instrument_bank`, `nitro/fs/fs_default_commands`, `fs_archives`,
`nitro/os/os_cp15_control`, `nitro/isd/isd_assert_output`, `msl/msl_exit_handlers`,
`nitro/isd/isd_cartridge_try_lock`, `isd_cartridge_unlock`, and
`nitro/card/card_removal` (calls through `InterruptState::`).
