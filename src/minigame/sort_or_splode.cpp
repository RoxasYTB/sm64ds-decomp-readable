#define BOMROOM_BOMB_SOUND_TRACK 4

#include "minigame/sort_or_splode.h"
#include "engine/render/sprite_attributes.h"
#include "nitro/hw/io_registers.h"
#include "base_types.h"
#include "nitro/gx/gx_vram_load.h"
#include "msl/msl_core.h"
#include "game/game_decls.h"
#include "engine/math/course_random.h"
#include "engine/math/calc.h"
#include "audio/sound_player.h"
#include "nitro/gx/gx_2d.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "nitro/gx/gx_background_control.h"
#include "game/player/player_controls.h"
#include "nitro/mi/mi_memory_ops.h"
#include "game/actor/spawn_params.h"
#include "audio/sound_ids.h"

#define BG2_LIFT_IDLE  0
#define BG2_LIFT_RAISE 1
#define BG2_LIFT_HOLD  2

#define BOMROOM_NUM_BOMBS         112
#define BOMROOM_NUM_MARKERS       2
#define BOMROOM_NUM_PEN_GATES     2
#define BOMROOM_NUM_HATCH_PANELS  2
#define BOMROOM_MAX_LEVEL         9998

#define BOMROOM_FIELD_W        0x100
#define BOMROOM_FIELD_H        0xb8
#define BOMROOM_RIGHT_PEN_X    0xc0
#define BOMROOM_LEFT_PEN_X     0x40
#define BOMROOM_PEN_TOP_Y      0x40
#define BOMROOM_PEN_BOTTOM_Y   0x80
#define BOMROOM_PEN_MID_Y      0x60
#define BOMB_RADIUS            12
#define BOMB_GATE_TOLERANCE    2
#define BOMB_CORNER_PUSH_SCALE 0xf
#define BOMB_GRAB_HALF_WIDTH   0xc
#define BOMB_GRAB_HALF_HEIGHT  0xf
#define BOMB_EXIT_RIGHT_X      0x110
#define BOMB_EXIT_LEFT_X       0x10

#define BOMROOM_ROUND_OVER_X   128
#define BOMROOM_ROUND_OVER_Y   192
#define BOMROOM_TALLY_X        0x80
#define BOMROOM_TALLY_Y        0xc
#define BOMROOM_SORT_TARGET    0x28
#define BOMROOM_BLAST_DELAY    96
#define BOMROOM_TALLY_DELAY    16
#define BOMROOM_TALLY_TICKS    4
#define BOMROOM_TALLY_END_DELAY 64
#define BOMROOM_LINEUP_DELAY   16
#define BOMROOM_RAND_MASK      0x7fff

#define BG2_LIFT_SPEED         FX32_CONST(3)
#define BG2_LIFT_TOP           0xc0

#define MARKER_TICKS               4
#define MARKER_FRAME_MASK          3
#define TOP_DOOR_TICKS             3
#define TOP_DOOR_LAST_FRAME        4
#define PEN_GATE_SPRITES_PER_COLOR 5
#define PEN_GATE_CLOSE_TICKS       4
#define PEN_GATE_OPEN_TICKS        5
#define PEN_GATE_LAST_LEVEL        4
#define PEN_GATE_HOLD_FRAMES       32
#define BG0_GATE_OPEN_X            0x100
#define HATCH_REVERT_TICKS         3
#define HATCH_ANIMATE_TICKS        5
#define HATCH_LAST_LEVEL           4
#define HATCH_NUDGE_LEVEL_1        2
#define HATCH_NUDGE_LEVEL_2        4
#define HATCH_MARKER_SHOW_LEVEL    3

#define BOMB_TYPE_FUSE_LOW   2
#define BOMB_TYPE_EXPLOSION  3
#define BOMB_PEN_RIGHT       2
#define BOMB_ACTIVE_COUNTED  2
#define BOMB_NONE_HELD       0xff
#define BOMB_WALK_SPEED     0x999
#define BOMB_FUSE_FRAMES    0x200
#define BOMB_FUSE_LOW_FRAMES 0x40
#define BOMB_FUSE_REFUND    0x40
#define BOMB_CHAIN_DELAY_FRAMES 32

#define BOMB_MARCH_OFFSCREEN 2
#define BOMB_MARCH_TO_LINE   3
#define BOMB_MARCH_LINED_UP  4

#define ROUND_END_TALLY  2
#define ROUND_END_FINISH 3

#define LINE_COLS_PER_COLOR 5
#define LINE_SLOTS_PER_ROW  10
#define LINE_SLOT_WIDTH     16
#define LINE_X0             0x38
#define LINE_ROW_HEIGHT     20
#define LINE_Y0             0xc0

#define SPAWN_STAGE_1_AT   3
#define SPAWN_STAGE_2_AT   9
#define SPAWN_STAGE_3_AT   15
#define SPAWN_STAGE_4_AT   21
#define SPAWN_STAGE_5_AT   27
#define SPAWN_STAGE_6_AT   33
#define SPAWN_STAGE_7_AT   57
#define SPAWN_STAGE_8_AT   92
#define SPAWN_STAGE_9_AT   132
#define SPAWN_STAGE_10_AT  159
#define SPAWN_STAGE_11_AT  198
#define SPAWN_STAGE_12_AT  300
#define SPAWN_STAGE_1  1
#define SPAWN_STAGE_2  2
#define SPAWN_STAGE_3  3
#define SPAWN_STAGE_4  4
#define SPAWN_STAGE_5  5
#define SPAWN_STAGE_6  6
#define SPAWN_STAGE_7  7
#define SPAWN_STAGE_8  8
#define SPAWN_STAGE_9  9
#define SPAWN_STAGE_10 10
#define SPAWN_STAGE_11 11
#define SPAWN_STAGE_12 12
#define SPAWN_TWO               2
#define SPAWN_STAGE_10_COUNT    4
#define SPAWN_STAGE_11_COUNT    3
#define SPAWN_STAGE_12_COUNT    6
#define SPAWN_WIDE_STEP         0x3000
#define SPAWN_NARROW_STEP       0x1800
#define SPAWN_JITTER_STEPS      4
#define SPAWN_MARCH_DELAY       4
#define SPAWN_TOP_ANGLE         0x2000
#define SPAWN_BOTTOM_ANGLE      0xa000
#define SPAWN_TOP_ANGLE_ODD     0x2800
#define SPAWN_BOTTOM_ANGLE_ODD  0xa800

#define BOMROOM_BLEND_PLANE2       0x1c
#define BOMROOM_BLEND_EV1          4
#define BOMROOM_BLEND_EV2          3
#define BOMROOM_BG3_PRIORITY_MAIN  2
#define BOMROOM_BG3_CHAR_OFFSET    0x4000
#define BOMROOM_BG_PLTT_OFFSET     0x180
#define BOMROOM_BG_PLTT_BYTES      0x80
#define BOMROOM_SCREEN_BYTES       0x800
#define BOMROOM_ELEVATOR_FILL      0xf23f
#define BOMROOM_ELEVATOR_FILL_BYTES 0x1000
#define BOMROOM_OBJ_PLTT_BYTES     0x100
#define BOMROOM_TOP_SCREEN_Y_OFFSET 0x20

#define TOP_DOOR_SHUT    0
#define TOP_DOOR_OPENING 1
#define TOP_DOOR_OPEN    2
#define TOP_DOOR_CLOSING 3

#define PEN_GATE_SHUT    0
#define PEN_GATE_OPENING 1
#define PEN_GATE_HOLD    2
#define PEN_GATE_CLOSING 3

#define HATCH_IDLE    0
#define HATCH_ANIMATE 1
#define HATCH_HELD    2
#define HATCH_REVERT  3

#define BOMB_WAITING     0
#define BOMB_WALK        1
#define BOMB_HELD        2
#define BOMB_CHAIN_DELAY 3
#define BOMB_EXPLODING   4
#define BOMB_IN_PEN      5
#define BOMB_MARCH       6

#define ROUND_SETUP     0
#define ROUND_STEP_START     1
#define ROUND_PLAY      2
#define ROUND_END       3
#define ROUND_GAME_OVER 4

extern "C" {
extern void hud_render_sprite(OamEntry* attr, int x, int y, int palette, int priority);
OamEntry s_bomroom_pen_gate_sprite0[5] = {
    { 0x8000, 0x01fd, 0x101a, 0x0000 }, { 0x80f0, 0x01fd, 0x101a, 0x0000 },
    { 0x0010, 0x01fd, 0x105a, 0x0000 }, { 0x0018, 0x01fd, 0x105a, 0x0000 },
    { 0x0020, 0x01fd, 0x101b, 0xffff },
};
OamEntry s_bomroom_pen_gate_sprite1[10] = {
    { 0x00ef, 0x4000, 0x1094, 0x0000 }, { 0x80ef, 0x0010, 0x1096, 0x0000 },
    { 0x40ff, 0x0000, 0x10d4, 0x0000 }, { 0x00ff, 0x0010, 0x10d6, 0x0000 },
    { 0x0017, 0x4000, 0x10d7, 0x0000 }, { 0x8017, 0x0010, 0x10d9, 0x0000 },
    { 0x4007, 0x0000, 0x10f4, 0x0000 }, { 0x0007, 0x0010, 0x10f6, 0x0000 },
    { 0x400f, 0x0000, 0x10b7, 0x0000 }, { 0x000f, 0x0010, 0x10b9, 0xffff },
};
OamEntry s_bomroom_pen_gate_sprite2[8] = {
    { 0x000f, 0x4000, 0x1014, 0x0000 }, { 0x800f, 0x0010, 0x1016, 0x0000 },
    { 0x401f, 0x0000, 0x1054, 0x0000 }, { 0x001f, 0x0010, 0x1056, 0x0000 },
    { 0x00ef, 0x4000, 0x1014, 0x0000 }, { 0x80ef, 0x0010, 0x1016, 0x0000 },
    { 0x40ff, 0x0000, 0x1054, 0x0000 }, { 0x00ff, 0x0010, 0x1056, 0xffff },
};
OamEntry s_bomroom_pen_gate_sprite3[4] = {
    { 0x800f, 0x8000, 0x1017, 0x0000 },
    { 0x800f, 0x4010, 0x1019, 0x0000 },
    { 0x80e7, 0x8000, 0x1097, 0x0000 },
    { 0x80e7, 0x4010, 0x1099, 0xffff },
};
OamEntry s_bomroom_pen_gate_sprite4[8] = {
    { 0x8010, 0x01fd, 0x101a, 0x0000 }, { 0x80e0, 0x01fd, 0x101a, 0x0000 },
    { 0x0000, 0x01fd, 0x101b, 0x0000 }, { 0x0030, 0x01fd, 0x101b, 0x0000 },
    { 0x00f0, 0x01fd, 0x105a, 0x0000 }, { 0x00f8, 0x01fd, 0x105a, 0x0000 },
    { 0x0020, 0x01fd, 0x105a, 0x0000 }, { 0x0028, 0x01fd, 0x105a, 0xffff },
};
OamEntry s_bomroom_pen_gate_sprite5[5] = {
    { 0x8000, 0x01fb, 0x101a, 0x0000 }, { 0x0010, 0x01fb, 0x105a, 0x0000 },
    { 0x0018, 0x01fb, 0x105a, 0x0000 }, { 0x0020, 0x01fb, 0x101b, 0x0000 },
    { 0x80f0, 0x01fb, 0x101a, 0xffff },
};
OamEntry s_bomroom_pen_gate_sprite6[6] = {
    { 0x80ef, 0x91f0, 0x1094, 0x0000 }, { 0x80ef, 0x51e8, 0x1096, 0x0000 },
    { 0x000f, 0x51f0, 0x10b7, 0x0000 }, { 0x800f, 0x11e8, 0x10b9, 0x0000 },
    { 0x401f, 0x11f0, 0x10f7, 0x0000 }, { 0x001f, 0x11e8, 0x10f9, 0xffff },
};
OamEntry s_bomroom_pen_gate_sprite7[8] = {
    { 0x000f, 0x51f0, 0x1014, 0x0000 }, { 0x800f, 0x11e8, 0x1016, 0x0000 },
    { 0x401f, 0x11f0, 0x1054, 0x0000 }, { 0x001f, 0x11e8, 0x1056, 0x0000 },
    { 0x00ef, 0x51f0, 0x1014, 0x0000 }, { 0x80ef, 0x11e8, 0x1016, 0x0000 },
    { 0x40ff, 0x11f0, 0x1054, 0x0000 }, { 0x00ff, 0x11e8, 0x1056, 0xffff },
};
OamEntry s_bomroom_pen_gate_sprite8[4] = {
    { 0x80e7, 0x91f0, 0x1097, 0x0000 },
    { 0x80e7, 0x51e8, 0x1099, 0x0000 },
    { 0x800f, 0x91f0, 0x1017, 0x0000 },
    { 0x800f, 0x51e8, 0x1019, 0xffff },
};
OamEntry s_bomroom_pen_gate_sprite9[8] = {
    { 0x8010, 0x01fb, 0x101a, 0x0000 }, { 0x0020, 0x01fb, 0x105a, 0x0000 },
    { 0x0028, 0x01fb, 0x105a, 0x0000 }, { 0x0030, 0x01fb, 0x101b, 0x0000 },
    { 0x80e0, 0x01fb, 0x101a, 0x0000 }, { 0x00f0, 0x01fb, 0x105a, 0x0000 },
    { 0x00f8, 0x01fb, 0x105a, 0x0000 }, { 0x0000, 0x01fb, 0x101b, 0xffff },
};
OamEntry* s_bomroom_pen_gate_sprites[] = {
    s_bomroom_pen_gate_sprite0, s_bomroom_pen_gate_sprite1, s_bomroom_pen_gate_sprite2,
    s_bomroom_pen_gate_sprite3, s_bomroom_pen_gate_sprite4, s_bomroom_pen_gate_sprite5,
    s_bomroom_pen_gate_sprite6, s_bomroom_pen_gate_sprite7, s_bomroom_pen_gate_sprite8,
    s_bomroom_pen_gate_sprite9,
};
extern const int s_bomroom_marker_y[2] = { 16, 180 };
extern const int s_bomroom_pen_gate_x[2] = { 0, 256 };
extern const int s_bomroom_hatch_panel_y[2] = { 8, 184 };
extern const int s_bomroom_hatch_panel_x[2] = { 128, 128 };
extern const int s_bomroom_pen_gate_y[2] = { 80, 80 };
extern const u16 s_bomroom_spawn_delays[16] = {
    96, 96, 96, 72, 48, 96, 72, 72, 96, 32, 96, 72, 96, 96, 96, 96,
};
OamEntry s_bomroom_hatch_panel_sprite0[6] = {
    { 0x00fb, 0x01f8, 0x101c, 0x0000 }, { 0x00fb, 0x01f0, 0x101c, 0x0000 },
    { 0x00fb, 0x01e8, 0x101c, 0x0000 }, { 0x00fb, 0x0000, 0x101c, 0x0000 },
    { 0x00fb, 0x0008, 0x101c, 0x0000 }, { 0x00fb, 0x0010, 0x101c, 0xffff },
};
OamEntry s_bomroom_hatch_panel_sprite1[4] = {
    { 0x40f8, 0x01e7, 0x1097, 0x0000 },
    { 0x00f8, 0x01f7, 0x1099, 0x0000 },
    { 0x40f8, 0x1009, 0x1097, 0x0000 },
    { 0x00f8, 0x1001, 0x1099, 0xffff },
};
OamEntry s_bomroom_hatch_panel_sprite2[4] = {
    { 0x80f0, 0x01e4, 0x101a, 0x0000 },
    { 0x80f0, 0x0014, 0x101a, 0x0000 },
    { 0x40f8, 0x01f0, 0x003c, 0x0000 },
    { 0x40f8, 0x0000, 0x003d, 0xffff },
};
OamEntry s_bomroom_hatch_panel_sprite3[6] = {
    { 0x40f8, 0x0018, 0x1097, 0x0000 }, { 0x00f8, 0x0028, 0x1099, 0x0000 },
    { 0x40f8, 0x11d8, 0x1097, 0x0000 }, { 0x00f8, 0x11d0, 0x1099, 0x0000 },
    { 0x40f8, 0x01f0, 0x005c, 0x0000 }, { 0x40f8, 0x0000, 0x005d, 0xffff },
};
OamEntry s_bomroom_hatch_panel_sprite4[6] = {
    { 0x00fb, 0x01e0, 0x101c, 0x0000 }, { 0x00fb, 0x01d8, 0x101c, 0x0000 },
    { 0x00fb, 0x01d0, 0x101c, 0x0000 }, { 0x00fb, 0x0018, 0x101c, 0x0000 },
    { 0x00fb, 0x0020, 0x101c, 0x0000 }, { 0x00fb, 0x0028, 0x101c, 0xffff },
};
OamEntry* s_bomroom_hatch_panel_sprites[] = {
    s_bomroom_hatch_panel_sprite0, s_bomroom_hatch_panel_sprite1, s_bomroom_hatch_panel_sprite2,
    s_bomroom_hatch_panel_sprite3, s_bomroom_hatch_panel_sprite4,
};
OamEntry s_bomroom_top_door_sprite0[8] = {
    { 0x00f4, 0x41e8, 0x1014, 0x0000 }, { 0x80f4, 0x01f8, 0x1016, 0x0000 },
    { 0x4004, 0x01e8, 0x1054, 0x0000 }, { 0x0004, 0x01f8, 0x1056, 0x0000 },
    { 0x00f4, 0x5008, 0x1014, 0x0000 }, { 0x80f4, 0x1000, 0x1016, 0x0000 },
    { 0x4004, 0x1008, 0x1054, 0x0000 }, { 0x0004, 0x1000, 0x1056, 0xffff },
};
OamEntry s_bomroom_top_door_sprite1[2] = {
    { 0x80f4, 0x81e8, 0x1017, 0x0000 },
    { 0x80f4, 0x9008, 0x1017, 0xffff },
};
OamEntry s_bomroom_top_door_sprite2[4] = {
    { 0x80f4, 0x41e5, 0x101f, 0x0000 },
    { 0x80f4, 0x4013, 0x101f, 0x0000 },
    { 0x0014, 0x01e5, 0x107a, 0x0000 },
    { 0x0014, 0x0013, 0x107a, 0xffff },
};
OamEntry s_bomroom_top_door_sprite3[4] = {
    { 0x80f4, 0x8017, 0x1017, 0x0000 },
    { 0x80f4, 0x4027, 0x1019, 0x0000 },
    { 0x80f4, 0x91d9, 0x1017, 0x0000 },
    { 0x80f4, 0x51d1, 0x1019, 0xffff },
};
OamEntry s_bomroom_top_door_sprite4[8] = {
    { 0x00f4, 0x4018, 0x1014, 0x0000 }, { 0x80f4, 0x0028, 0x1016, 0x0000 },
    { 0x4004, 0x0018, 0x1054, 0x0000 }, { 0x0004, 0x0028, 0x1056, 0x0000 },
    { 0x00f4, 0x51d8, 0x1014, 0x0000 }, { 0x80f4, 0x11d0, 0x1016, 0x0000 },
    { 0x4004, 0x11d8, 0x1054, 0x0000 }, { 0x0004, 0x11d0, 0x1056, 0xffff },
};
OamEntry* s_bomroom_top_door_sprites[] = {
    s_bomroom_top_door_sprite0, s_bomroom_top_door_sprite1, s_bomroom_top_door_sprite2,
    s_bomroom_top_door_sprite3, s_bomroom_top_door_sprite4,
};

extern unsigned char* s_bomroom_bomb_frame_times[];
extern unsigned char s_bomroom_bomb_frame_counts[];
extern void mg_render_sprite_both(OamEntry* attr, int x, int y, int palette, int priority);
extern unsigned char* s_bomroom_bomb_sprites[];
extern unsigned char* s_bomroom_bomb_lit_sprites[];
extern "C" char s_bomroom_bombs_sprite0[];
extern "C" char s_bomroom_bombs_sprite1[];
extern "C" char s_bomroom_bombs_sprite2[];
extern "C" char s_bomroom_bombs_sprite3[];
extern "C" char s_bomroom_bombs_sprite4[];
extern "C" char s_bomroom_bombs_sprite5[];
extern "C" char s_bomroom_bombs_sprite6[];
extern "C" char s_bomroom_bombs_sprite7[];
extern "C" char s_bomroom_bombs_sprite8[];
extern "C" char s_bomroom_bombs_sprite9[];
extern "C" char s_bomroom_bombs_sprite10[];
extern "C" char s_bomroom_bombs_sprite11[];
extern "C" char s_bomroom_bombs_sprite12[];
extern "C" char s_bomroom_bombs_sprite13[];
extern "C" char s_bomroom_bombs_sprite14[];
extern "C" char s_bomroom_bombs_sprite15[];
extern "C" char s_bomroom_bombs_sprite16[];
extern "C" char s_bomroom_bombs_sprite17[];
extern "C" char s_bomroom_bombs_sprite18[];
extern "C" char s_bomroom_bombs_sprite19[];
extern "C" char s_bomroom_bombs_sprite20[];
extern "C" char s_bomroom_bombs_sprite21[];
extern "C" char s_bomroom_bombs_sprite22[];
extern "C" char s_bomroom_bombs_sprite23[];
extern OamEntry* s_bomroom_bombs_sprites[];
extern void render_oam_main_screen(OamEntry* oam, int x, int y, int palette, int priority);
OamEntry s_bomroom_round_over_sprite0[21] = {
    { 0x00f8, 0x01f8, 0x011d, 0x0000 }, { 0x00f8, 0x01f0, 0x011d, 0x0000 },
    { 0x00f8, 0x01e8, 0x011d, 0x0000 }, { 0x00f8, 0x01e0, 0x011d, 0x0000 },
    { 0x00f8, 0x01d8, 0x011d, 0x0000 }, { 0x00f8, 0x01d0, 0x011d, 0x0000 },
    { 0x00f8, 0x01c8, 0x011d, 0x0000 }, { 0x00f8, 0x01c0, 0x011d, 0x0000 },
    { 0x00f8, 0x01b8, 0x011d, 0x0000 }, { 0x00f8, 0x01b0, 0x011d, 0x0000 },
    { 0x00f8, 0x0040, 0x011d, 0x0000 }, { 0x00f8, 0x0038, 0x011d, 0x0000 },
    { 0x00f8, 0x0030, 0x011d, 0x0000 }, { 0x00f8, 0x0028, 0x011d, 0x0000 },
    { 0x00f8, 0x0020, 0x011d, 0x0000 }, { 0x00f8, 0x0018, 0x011d, 0x0000 },
    { 0x00f8, 0x0010, 0x011d, 0x0000 }, { 0x00f8, 0x0008, 0x011d, 0x0000 },
    { 0x00f8, 0x0000, 0x011d, 0x0000 }, { 0x00f8, 0x01f8, 0x011d, 0x0000 },
    { 0x00f8, 0x0048, 0x011d, 0xffff },
};
OamEntry* s_bomroom_round_over_sprites = s_bomroom_round_over_sprite0;
OamEntry s_bomroom_marker_plain_sprite0[8] = {
    { 0x00f0, 0x41f0, 0x0110, 0x0000 }, { 0x4000, 0x01f0, 0x0150, 0x0000 },
    { 0x80f0, 0x0000, 0x0111, 0x0000 }, { 0x0000, 0x0000, 0x0151, 0x0000 },
    { 0x80f0, 0x0008, 0x0112, 0x0000 }, { 0x0000, 0x0008, 0x0152, 0x0000 },
    { 0x80f8, 0x0010, 0x0133, 0x0000 }, { 0x00f0, 0x0010, 0x0154, 0xffff },
};
OamEntry s_bomroom_marker_plain_sprite1[8] = {
    { 0x00f0, 0x41f0, 0x0114, 0x0000 }, { 0x80f0, 0x0000, 0x0115, 0x0000 },
    { 0x80f0, 0x0008, 0x0116, 0x0000 }, { 0x4000, 0x01f0, 0x0150, 0x0000 },
    { 0x4000, 0x0000, 0x0151, 0x0000 }, { 0x0000, 0x0010, 0x0153, 0x0000 },
    { 0x00f8, 0x0010, 0x0133, 0x0000 }, { 0x00f0, 0x0010, 0x0154, 0xffff },
};
OamEntry s_bomroom_marker_plain_sprite2[7] = {
    { 0x00f0, 0x41f0, 0x0117, 0x0000 }, { 0x00f0, 0x4000, 0x0118, 0x0000 },
    { 0x4000, 0x01f0, 0x0150, 0x0000 }, { 0x4000, 0x0000, 0x0151, 0x0000 },
    { 0x0000, 0x0010, 0x0153, 0x0000 }, { 0x00f8, 0x0010, 0x0133, 0x0000 },
    { 0x00f0, 0x0010, 0x0154, 0xffff },
};
OamEntry s_bomroom_marker_plain_sprite3[7] = {
    { 0x00f0, 0x41f0, 0x011a, 0x0000 }, { 0x00f0, 0x4000, 0x011b, 0x0000 },
    { 0x4000, 0x01f0, 0x0150, 0x0000 }, { 0x4000, 0x0000, 0x0151, 0x0000 },
    { 0x0000, 0x0010, 0x0153, 0x0000 }, { 0x00f8, 0x0010, 0x0133, 0x0000 },
    { 0x00f0, 0x0010, 0x0154, 0xffff },
};
OamEntry* s_bomroom_marker_plain_sprites[] = { s_bomroom_marker_plain_sprite0,
                                              s_bomroom_marker_plain_sprite1,
                                              s_bomroom_marker_plain_sprite2,
                                              s_bomroom_marker_plain_sprite3 };
OamEntry s_bomroom_marker_lit_sprite0[3] = {
    { 0x40fc, 0x21f0, 0x0134, 0x0000 },
    { 0x40fc, 0x2000, 0x0135, 0x0000 },
    { 0x00fc, 0x0010, 0x0113, 0xffff },
};
OamEntry s_bomroom_marker_lit_sprite1[3] = {
    { 0x40fc, 0x21f0, 0x0137, 0x0000 },
    { 0x40fc, 0x2000, 0x0138, 0x0000 },
    { 0x00fc, 0x0010, 0x0113, 0xffff },
};
OamEntry s_bomroom_marker_lit_sprite2[3] = {
    { 0x40fc, 0x21f0, 0x013a, 0x0000 },
    { 0x40fc, 0x2000, 0x013b, 0x0000 },
    { 0x00fc, 0x0010, 0x0113, 0xffff },
};
OamEntry s_bomroom_marker_lit_sprite3[3] = {
    { 0x40fc, 0x21f0, 0x0130, 0x0000 },
    { 0x40fc, 0x2000, 0x0131, 0x0000 },
    { 0x00fc, 0x0010, 0x0113, 0xffff },
};
OamEntry* s_bomroom_marker_lit_sprites[] = { s_bomroom_marker_lit_sprite0,
                                            s_bomroom_marker_lit_sprite1,
                                            s_bomroom_marker_lit_sprite2,
                                            s_bomroom_marker_lit_sprite3 };
extern int mg_get_submitted_score(void);
extern void* load_file(int handle);
extern void decompress_lz16(void* src, void* dst);

extern u8 g_main_screen_layers;
extern u8 g_sub_screen_layers;
}
extern int screen_x_to_pan(int a);
extern int sound_keep_looping_with_track_params(
        int reg_id, int seq_arc_no, int index, int flags, int volume, int pitch, int pan, short fade_frames
);

enum DScMgBomroomCAssetId {
    ASSET_D_2D_BLUE_SHADOW_NSC_BIN = 0x0002,
    ASSET_D_2D_ELEVATOR_NSC_BIN = 0x0003,
    ASSET_D_2D_LIGHT_UP_NSC_BIN = 0x0007,
    ASSET_D_2D_MG_BG_BOMROOM_DOWN_NSC_BIN = 0x0022,
    ASSET_D_2D_MG_BG_BOMROOM_NCG_BIN = 0x0023,
    ASSET_D_2D_MG_BG_BOMROOM_NCL_BIN = 0x0024,
    ASSET_D_2D_MG_BG_BOMROOM_UP_NSC_BIN = 0x0025,
    ASSET_D_2D_MG_BOMROOM_NCG_BIN = 0x00b5,
    ASSET_D_2D_MG_BOMROOM_NCL_BIN = 0x00b6,
};

#define BOMROOM_RAND(n) (((((u32)random_int_internal(&g_minigame_rng.value) >> 16) & 0x7fff) * (n)) >> 15)

typedef void (dScMgBomroom_c::*PMF)(int);
typedef void (dScMgBomroom_c::*pm_fv)();

static inline void set_scene_level(dScMgBase_c* scene, u32 level)
{
    scene->m_level = level;
    if (scene->m_level > BOMROOM_MAX_LEVEL)
        scene->m_level = BOMROOM_MAX_LEVEL;
}

#pragma defer_codegen off

dScMgBomroom_c::~dScMgBomroom_c()
{ }

void dScMgBomroom_c::draw_round_over()
{
    if (m_round_over == 0)
        return;
    render_oam_main_screen(s_bomroom_round_over_sprites, BOMROOM_ROUND_OVER_X, BOMROOM_ROUND_OVER_Y, -1, 1);
}

void dScMgBomroom_c::set_round_over()
{
    m_round_over = 1;
}

void dScMgBomroom_c::update_bg2_lift()
{
    u8 state = m_bg2_state;

    if (state == BG2_LIFT_IDLE) {
        return;
    }

    if (state == BG2_LIFT_RAISE) {
        s32 v;
        s32 shifted;
        m_bg2_y += BG2_LIFT_SPEED;
        v = m_bg2_y;
        shifted = v >> 0xc;
        if (shifted >= BG2_LIFT_TOP) {
            m_bg2_y = (BG2_LIFT_TOP << 12);
            m_bg2_state = BG2_LIFT_HOLD;
            shifted = BG2_LIFT_TOP;
            m_bg2_hold = shifted;
            Audio::play_bank2_2_d(NCS_SE_MGS_ELEVAT1);
            hide_exploded_bombs();
        }
        set_bg2_offset(0, shifted);
        return;
    }

    if (state != BG2_LIFT_HOLD) {
        return;
    }

    if (m_bg2_hold != 0) {
        m_bg2_hold -= 1;
        if (m_bg2_hold != 0) {
            return;
        }
        Audio::play_bank2_2_d(NCS_SE_MGS_ELEVAT2);
        return;
    }

    {
        s32 v;
        s32 shifted;
        m_bg2_y -= BG2_LIFT_SPEED;
        v = m_bg2_y;
        shifted = v >> 0xc;
        if (shifted <= 0) {
            shifted = 0;
            m_bg2_y = 0;
            m_bg2_state = BG2_LIFT_IDLE;
            Audio::play_bank2_2_d(NCS_SE_MGS_ELEVAT1);
        }
        set_bg2_offset(0, shifted);
    }
}

void dScMgBomroom_c::reset_bg2_lift()
{
    m_bg2_y = 0;
    m_bg2_state = BG2_LIFT_IDLE;
    m_bg2_hold = 0;
    set_bg2_offset(0, 0);
}

void dScMgBomroom_c::marker_draw_all()
{
    int i;
    for (i = 0; i < BOMROOM_NUM_MARKERS; i++) {
        if (m_markers[i].gate != 0) {
            int xv = m_markers[i].x;
            int yv = m_markers[i].y;
            int idx = m_markers[i].idx;
            int sx = xv >> 12;
            int sy = yv >> 12;
            hud_render_sprite(
                    (i != 0) ? s_bomroom_marker_lit_sprites[idx] : s_bomroom_marker_plain_sprites[idx],
                    sx,
                    sy,
                    -1,
                    1
            );
        }
    }
}

void dScMgBomroom_c::marker_update_all()
{
    int i;
    for (i = 0; i < BOMROOM_NUM_MARKERS; i++) {
        if (m_markers[i].state) {
            m_markers[i].timer = m_markers[i].timer + 1;
            if (m_markers[i].timer >= MARKER_TICKS) {
                m_markers[i].timer = 0;
                m_markers[i].idx = m_markers[i].idx + 1;
                m_markers[i].idx = m_markers[i].idx & MARKER_FRAME_MASK;
            }
        }
    }
}

void dScMgBomroom_c::marker_show(int idx)
{
    m_markers[idx].state = 1;
    m_markers[idx].gate = 1;
    m_markers[idx].x = FX32_CONST(128);
    m_markers[idx].y = s_bomroom_marker_y[idx] << 12;
    m_markers[idx].timer = 0;
    m_markers[idx].idx = 0;
}

void dScMgBomroom_c::marker_hide_all()
{
    int slot;
    for (slot = 0; slot < BOMROOM_NUM_MARKERS; slot++) {
        m_markers[slot].state = 0;
        m_markers[slot].gate = 0;
    }
}

void bomroom_draw_score(void)
{
    mg_draw_top_right_counter(mg_get_submitted_score(), 4);
}

void dScMgBomroom_c::top_door_close()
{
    m_top_door[0].state = TOP_DOOR_CLOSING;
    Audio::play_bank2_2_d(NCS_SE_MGS_DOORCLS);
}

void dScMgBomroom_c::top_door_open()
{
    m_top_door[0].state = TOP_DOOR_OPENING;
    Audio::play_bank2_2_d(NCS_SE_MGS_DOOROPN);
}

void dScMgBomroom_c::top_door_draw()
{
    if (m_top_door[0].level == 0)
        return;
    render_oam_main_screen(
            s_bomroom_top_door_sprites[m_top_door[0].idx],
            m_top_door[0].x >> 0xc,
            m_top_door[0].y >> 0xc,
            -1,
            2
    );
}

void dScMgBomroom_c::top_door_state_closing(int index)
{
    if (m_top_door[index].idx != 0) {
        m_top_door[index].timer++;
        if (m_top_door[index].timer < TOP_DOOR_TICKS)
            return;
        m_top_door[index].timer = 0;
        m_top_door[index].idx--;
    } else {
        m_top_door[index].state = TOP_DOOR_SHUT;
    }
}

void dScMgBomroom_c::top_door_state_open(int index)
{ }

void dScMgBomroom_c::top_door_state_opening(int index)
{
    if (m_top_door[index].idx >= TOP_DOOR_LAST_FRAME) {
        m_top_door[index].idx = TOP_DOOR_LAST_FRAME;
        m_top_door[index].state = TOP_DOOR_OPEN;
        return;
    }
    m_top_door[index].timer++;
    if (m_top_door[index].timer < TOP_DOOR_TICKS) {
        return;
    }
    m_top_door[index].timer = 0;
    m_top_door[index].idx++;
    if (m_top_door[index].idx >= TOP_DOOR_LAST_FRAME) {
        m_top_door[index].idx = TOP_DOOR_LAST_FRAME;
        m_top_door[index].state = TOP_DOOR_OPEN;
    }
}

void dScMgBomroom_c::top_door_state_shut(int index)
{
    m_top_door[index].timer = 0;
}

extern "C" PMF s_bomroom_top_door_state_table[];
void dScMgBomroom_c::top_door_update()
{
    if (!m_top_door[0].gate)
        return;
    (this->*s_bomroom_top_door_state_table[m_top_door[0].state])(0);
}

void dScMgBomroom_c::top_door_show()
{
    m_top_door[0].gate = 1;
    m_top_door[0].state = TOP_DOOR_SHUT;
    m_top_door[0].idx = 0;
    m_top_door[0].level = 1;
    m_top_door[0].timer = 0;
    m_top_door[0].x = FX32_CONST(128);
    m_top_door[0].y = FX32_CONST(8);
}

void dScMgBomroom_c::top_door_hide()
{
    m_top_door[0].gate = 0;
    m_top_door[0].level = 0;
}

void dScMgBomroom_c::pen_gate_draw_all()
{
    int i;
    for (i = 0; i < BOMROOM_NUM_PEN_GATES; i++) {
        int xv = m_pen_gates[i].x >> 12;
        int yv = m_pen_gates[i].y >> 12;
        int k = m_pen_gates[i].level;
        if (i != 0)
            k += PEN_GATE_SPRITES_PER_COLOR;
        hud_render_sprite(s_bomroom_pen_gate_sprites[k], xv, yv, -1, -1);
    }
}

void dScMgBomroom_c::pen_gate_state_closing(int index)
{
    if (m_pen_gates[index].level != 0) {
        m_pen_gates[index].timer++;
        if (m_pen_gates[index].timer < PEN_GATE_CLOSE_TICKS)
            return;
        m_pen_gates[index].timer = 0;
        m_pen_gates[index].level--;
    } else {
        m_pen_gates[index].state = PEN_GATE_SHUT;
    }
}

void dScMgBomroom_c::pen_gate_state_hold(int index)
{
    if (m_pen_gates[index].timer != 0) {
        m_pen_gates[index].timer--;
        if ((s16)m_pen_gates[index].timer < 0)
            m_pen_gates[index].timer = 0;
        return;
    }

    m_pen_gates[index].state = PEN_GATE_CLOSING;
}

void dScMgBomroom_c::pen_gate_state_opening(int index)
{
    m_pen_gates[index].timer++;
    if (m_pen_gates[index].timer < PEN_GATE_OPEN_TICKS)
        return;
    m_pen_gates[index].timer = 0;
    m_pen_gates[index].level++;
    if (m_pen_gates[index].level >= PEN_GATE_LAST_LEVEL) {
        m_pen_gates[index].state = PEN_GATE_HOLD;
        m_pen_gates[index].timer = PEN_GATE_HOLD_FRAMES;
    }
}

void dScMgBomroom_c::pen_gate_state_shut(int index)
{
    m_pen_gates[index].timer = 0;
}

extern "C" PMF s_bomroom_pen_gate_state_table[];
void dScMgBomroom_c::pen_gate_update_all()
{
    for (int slot = 0; slot < BOMROOM_NUM_PEN_GATES; slot++) {
        if (m_pen_gates[slot].gate) {
            u8 state = m_pen_gates[slot].state;
            (this->*s_bomroom_pen_gate_state_table[state])(slot);
        }
    }
}

void dScMgBomroom_c::pen_gate_show_all()
{
    int i;
    for (i = 0; i < BOMROOM_NUM_PEN_GATES; i++) {
        m_pen_gates[i].gate = 1;
        m_pen_gates[i].state = PEN_GATE_SHUT;
        m_pen_gates[i].idx = 1;
        m_pen_gates[i].x = s_bomroom_pen_gate_x[i] << 0xc;
        m_pen_gates[i].y = s_bomroom_pen_gate_y[i] << 0xc;
        m_pen_gates[i].level = 0;
        m_pen_gates[i].timer = 0;
    }
}

void dScMgBomroom_c::pen_gate_open(int index)
{
    unsigned char st = m_pen_gates[index].state;
    if (st != 0) {
        if (st == PEN_GATE_HOLD) {
            m_pen_gates[index].timer = PEN_GATE_HOLD_FRAMES;
        } else {
            m_pen_gates[index].state = PEN_GATE_OPENING;
        }
        return;
    }
    m_pen_gates[index].state = PEN_GATE_OPENING;
    set_bg0_offset(BG0_GATE_OPEN_X, 0);
}

void dScMgBomroom_c::pen_gate_hide_all()
{
    int slot;
    for (slot = 0; slot < BOMROOM_NUM_PEN_GATES; slot++) {
        m_pen_gates[slot].gate = 0;
        m_pen_gates[slot].idx = 0;
    }
}

void dScMgBomroom_c::hatch_panel_draw_all()
{
    int i;
    for (i = 0; i < BOMROOM_NUM_HATCH_PANELS; i++) {
        if (m_hatch_panels[i].idx != 0) {
            int xv = m_hatch_panels[i].x >> 12;
            int yv = m_hatch_panels[i].y >> 12;
            int k = m_hatch_panels[i].level;
            OamEntry* v = (i == 0) ? s_bomroom_top_door_sprites[k] : s_bomroom_hatch_panel_sprites[k];
            hud_render_sprite(v, xv, yv, -1, 1);
        }
    }
}

void dScMgBomroom_c::hatch_panel_state_revert(int index)
{
    if (m_hatch_panels[index].level != 0) {
        m_hatch_panels[index].timer++;
        if (m_hatch_panels[index].timer < HATCH_REVERT_TICKS)
            return;
        m_hatch_panels[index].timer = 0;
        m_hatch_panels[index].level--;
    } else {
        m_hatch_panels[index].state = HATCH_IDLE;
    }
}

void dScMgBomroom_c::hatch_panel_state_held(int index)
{ }

void dScMgBomroom_c::hatch_panel_state_animate(int index)
{
    m_hatch_panels[index].timer += 1;
    if (m_hatch_panels[index].timer < HATCH_ANIMATE_TICKS)
        return;
    m_hatch_panels[index].timer = 0;
    m_hatch_panels[index].level += 1;
    if (index == 0) {
        u8 level = m_hatch_panels[index].level;
        if (level == HATCH_NUDGE_LEVEL_1 || level == HATCH_NUDGE_LEVEL_2) {
            m_markers[0].y += FX32_CONST(8);
        }
    }
    if (m_hatch_panels[index].level == HATCH_MARKER_SHOW_LEVEL && index == 1)
        marker_show(index);
    if (m_hatch_panels[index].level >= HATCH_LAST_LEVEL)
        m_hatch_panels[index].state = HATCH_HELD;
}

void dScMgBomroom_c::hatch_panel_state_idle(int index)
{
    m_hatch_panels[index].timer = 0;
}

extern "C" PMF s_bomroom_hatch_panel_state_table[];
void dScMgBomroom_c::hatch_panel_update_all()
{
    for (int slot = 0; slot < BOMROOM_NUM_HATCH_PANELS; slot++) {
        if (m_hatch_panels[slot].gate) {
            u8 state = m_hatch_panels[slot].state;
            (this->*s_bomroom_hatch_panel_state_table[state])(slot);
        }
    }
}

void dScMgBomroom_c::hatch_panel_show_all()
{
    int i;
    for (i = 0; i < BOMROOM_NUM_HATCH_PANELS; i++) {
        m_hatch_panels[i].gate = 1;
        m_hatch_panels[i].state = HATCH_IDLE;
        m_hatch_panels[i].x = s_bomroom_hatch_panel_x[i] << 0xc;
        m_hatch_panels[i].y = s_bomroom_hatch_panel_y[i] << 0xc;
        m_hatch_panels[i].level = 0;
        m_hatch_panels[i].timer = 0;
        m_hatch_panels[i].idx = 1;
    }
}

void dScMgBomroom_c::hatch_panel_hide_all()
{
    int slot;
    for (slot = 0; slot < BOMROOM_NUM_HATCH_PANELS; slot++) {
        m_hatch_panels[slot].gate = 0;
        m_hatch_panels[slot].idx = 0;
    }
}

void dScMgBomroom_c::hatch_panel_activate(int index)
{
    if (m_hatch_panels[index].state != HATCH_IDLE)
        return;
    m_hatch_panels[index].state = HATCH_ANIMATE;
    Audio::play_bank2_2_d(NCS_SE_MGS_DOOROPN);
    if (index != 0)
        return;
    marker_show(index);
}

void dScMgBomroom_c::draw_remaining()
{
    if (m_show_tally == 0)
        return;
    mg_draw_big_number(BOMROOM_TALLY_X, BOMROOM_TALLY_Y, m_tally_count, 1, -1, 0, 0);
}

void dScMgBomroom_c::count_sorted_bombs()
{
    int plain, colored, i;
    colored = 0;
    plain = 0;
    for (i = 0; i < BOMROOM_NUM_BOMBS; i++) {
        if (m_bombs[i].active == 0)
            continue;
        if (m_bombs[i].state != BOMB_IN_PEN)
            continue;
        if (m_bombs[i].color != 0)
            colored++;
        else
            plain++;
    }
    if (plain >= BOMROOM_SORT_TARGET) {
        m_scene_state = ROUND_END;
        m_sub_state = 0;
        m_blast_pen = 0;
        m_win_color = 0;
        set_scene_level(this, m_level + 1);
        m_fuses_frozen = 1;
        Audio::play_bank2_2_d(NCS_SE_MGS_BWHIST);
    } else if (colored >= BOMROOM_SORT_TARGET) {
        m_scene_state = ROUND_END;
        m_sub_state = 0;
        m_blast_pen = 0;
        m_win_color = 1;
        set_scene_level(this, m_level + 1);
        m_fuses_frozen = 1;
        Audio::play_bank2_2_d(NCS_SE_MGS_BWHIST);
    }
}

void dScMgBomroom_c::on_bomb_exploded(int picked)
{
    int i;
    for (i = 0; i < BOMROOM_NUM_BOMBS; i++) {
        if (m_bombs[i].active == 0 || i == picked)
            continue;
        if (m_bombs[picked].pen == 0) {
            if (m_bombs[i].state != BOMB_IN_PEN) {
                m_bombs[i].state = BOMB_CHAIN_DELAY;
                m_bombs[i].march_delay = BOMB_CHAIN_DELAY_FRAMES;
            }
        } else {
            if (m_bombs[i].state == BOMB_IN_PEN && m_bombs[i].color + 1 == m_bombs[picked].pen) {
                m_bombs[i].state = BOMB_CHAIN_DELAY;
                m_bombs[i].march_delay = BOMB_CHAIN_DELAY_FRAMES;
            }
            if (m_bombs[i].state <= BOMB_WALK) {
                m_bombs[i].state = BOMB_CHAIN_DELAY;
                m_bombs[i].march_delay = BOMB_CHAIN_DELAY_FRAMES;
            }
        }
    }
    if (m_blast_pen != 0)
        return;
    m_blast_pen = m_bombs[picked].pen + 1;
    m_state_timer = BOMROOM_BLAST_DELAY;
    m_scene_state = ROUND_END;
    m_sub_state = 0;
}

void dScMgBomroom_c::bomb_animate(int index)
{
    int type;
    int frame;
    int max;

    m_bombs[index].counter += 1;
    type = m_bombs[index].type;
    frame = m_bombs[index].frame;

    if (type != BOMB_TYPE_EXPLOSION && type != 0 && m_scene_state != ROUND_END) {
        m_bombs[index].sound = sound_keep_looping_with_track_params(
                m_bombs[index].sound,
                NCS_SEQARC_SYSTEM,
                NCS_SE_MGS_BSMOKE,
                BOMROOM_BOMB_SOUND_TRACK,
                0,
                0,
                screen_x_to_pan(m_bombs[index].x),
                0
        );
    }

    if (m_bombs[index].counter >= s_bomroom_bomb_frame_times[type][frame]) {
        frame++;
        m_bombs[index].frame = frame;
        m_bombs[index].counter = 0;
        if (type != BOMB_TYPE_EXPLOSION && m_bombs[index].state != BOMB_HELD
            && (type != 0 || m_bombs[index].state != BOMB_IN_PEN)) {
            if (m_bombs[index].active == 1 && m_scene_state != ROUND_END) {
                if (m_bombs[index].color != 0) {
                    play_bank2_at_screen_x(NCS_SE_MGS_BSTEP_B, m_bombs[index].x);
                } else {
                    play_bank2_at_screen_x(NCS_SE_MGS_BSTPE_R, m_bombs[index].x);
                }
            }
        }
        if (type == BOMB_TYPE_EXPLOSION && frame == 1) {
            play_bank2_at_screen_x(NCS_SE_MGS_BOMBOM, m_bombs[index].x);
        }
    }

    max = s_bomroom_bomb_frame_counts[type];
    if (frame < max) {
        return;
    }
    if (type == BOMB_TYPE_EXPLOSION) {
        m_bombs[index].active = 0;
        m_bombs[index].visible = 0;
    } else {
        max = 0;
    }
    m_bombs[index].frame = max;
}

void dScMgBomroom_c::bomb_check_sorted(int index)
{
    u8 color = m_bombs[index].color;
    int x = m_bombs[index].x >> 0xc;
    int y = m_bombs[index].y >> 0xc;
    if (color != 0) {
        if (x <= BOMROOM_RIGHT_PEN_X)
            return;
        if (y <= BOMROOM_PEN_TOP_Y)
            return;
        if (y >= BOMROOM_PEN_BOTTOM_Y)
            return;
        m_bombs[index].state = BOMB_IN_PEN;
        m_bombs[index].type = 0;
        m_bombs[index].frame = 0;
        m_bombs[index].counter = 0;
        m_bombs[index].speed = BOMB_WALK_SPEED;
        play_bank2_at_screen_x(NCS_SE_MGS_BSMKDWN, m_bombs[index].x);
    } else {
        if (x >= BOMROOM_LEFT_PEN_X)
            return;
        if (y <= BOMROOM_PEN_TOP_Y)
            return;
        if (y >= BOMROOM_PEN_BOTTOM_Y)
            return;
        m_bombs[index].state = BOMB_IN_PEN;
        m_bombs[index].type = 0;
        m_bombs[index].frame = 0;
        m_bombs[index].counter = 0;
        m_bombs[index].speed = BOMB_WALK_SPEED;
        play_bank2_at_screen_x(NCS_SE_MGS_BSMKDWN, m_bombs[index].x);
    }
}

void dScMgBomroom_c::bomb_check_wrong_pen(int index)
{
    unsigned char color = m_bombs[index].color;
    int x = m_bombs[index].x >> 12;
    int y = m_bombs[index].y >> 12;

    if (color != 0) {
        if (x >= BOMROOM_LEFT_PEN_X)
            return;
        if (y <= BOMROOM_PEN_TOP_Y)
            return;
        if (y >= BOMROOM_PEN_BOTTOM_Y)
            return;
        m_bombs[index].fuse = 0;
        m_bombs[index].state = BOMB_EXPLODING;
        m_bombs[index].type = BOMB_TYPE_EXPLOSION;
        m_bombs[index].frame = 0;
        m_bombs[index].counter = 0;
        m_bombs[index].pen = 1;
        m_bombs[index].exploded = 1;
        on_bomb_exploded(index);
    } else {
        if (x <= BOMROOM_RIGHT_PEN_X)
            return;
        if (y <= BOMROOM_PEN_TOP_Y)
            return;
        if (y >= BOMROOM_PEN_BOTTOM_Y)
            return;
        m_bombs[index].fuse = 0;
        m_bombs[index].state = BOMB_EXPLODING;
        m_bombs[index].type = BOMB_TYPE_EXPLOSION;
        m_bombs[index].frame = 0;
        m_bombs[index].counter = 0;
        m_bombs[index].pen = BOMB_PEN_RIGHT;
        m_bombs[index].exploded = 1;
        on_bomb_exploded(index);
    }
}

void dScMgBomroom_c::bomb_check_grab(int index)
{
    u8 slot = g_active_player_slot;
    int touch_began = 0;
    int dx, dy;
    if (g_touch_info[slot].held != 0)
        touch_began = g_touch_info[slot].edge != 0;
    if (touch_began == 0)
        return;
    if (m_held_color != BOMB_NONE_HELD)
        return;
    dx = g_touch_info[slot].x - (m_bombs[index].x >> 0xc);
    dy = g_touch_info[slot].y - (m_bombs[index].y >> 0xc);
    if (dx > BOMB_GRAB_HALF_WIDTH)
        return;
    if (dx < -BOMB_GRAB_HALF_WIDTH)
        return;
    if (dy > BOMB_GRAB_HALF_HEIGHT)
        return;
    if (dy < -BOMB_GRAB_HALF_HEIGHT)
        return;
    m_held_color = m_bombs[index].color;
    m_bombs[index].type = 1;
    m_bombs[index].state = BOMB_HELD;
    m_bombs[index].grab_x = dx << 0xc;
    m_bombs[index].grab_y = dy << 0xc;
    m_bombs[index].over_pen = 0;
    play_bank2_at_screen_x(NCS_SE_MGS_TUKAMU, m_bombs[index].x);
}

void dScMgBomroom_c::bomb_push_apart(int index)
{
    int x, y, py, dx, dy1, ang, a, dy2, sy, px;

    x = m_bombs[index].x >> 12;
    y = m_bombs[index].y >> 12;

    if (x + BOMB_RADIUS > BOMROOM_FIELD_W) {
        m_bombs[index].angle = DEG(180) - m_bombs[index].angle;
        m_bombs[index].x = FX32_CONST(244);
    } else if (x - BOMB_RADIUS < 0) {
        m_bombs[index].angle = DEG(180) - m_bombs[index].angle;
        m_bombs[index].x = FX32_CONST(12);
    }

    if (y + BOMB_RADIUS > BOMROOM_FIELD_H) {
        m_bombs[index].angle = 0 - m_bombs[index].angle;
        m_bombs[index].y = FX32_CONST(172);
    } else if (y - BOMB_RADIUS < 0) {
        m_bombs[index].angle = 0 - m_bombs[index].angle;
        m_bombs[index].y = FX32_CONST(12);
    }

    px = m_bombs[index].x >> 12;
    py = m_bombs[index].y >> 12;

    if (px + BOMB_RADIUS > BOMROOM_RIGHT_PEN_X && py + BOMB_RADIUS > BOMROOM_PEN_TOP_Y
        && py - BOMB_RADIUS < BOMROOM_PEN_BOTTOM_Y) {
        dx = px - BOMROOM_RIGHT_PEN_X;
        dy1 = py - BOMROOM_PEN_TOP_Y;
        dy2 = BOMROOM_PEN_BOTTOM_Y - py;
        if (px <= BOMROOM_RIGHT_PEN_X && py >= BOMROOM_PEN_TOP_Y && py <= BOMROOM_PEN_BOTTOM_Y) {
            m_bombs[index].angle = DEG(180) - m_bombs[index].angle;
            m_bombs[index].x = FX32_CONST(180);
        } else if (px > BOMROOM_RIGHT_PEN_X && py < BOMROOM_PEN_TOP_Y) {
            m_bombs[index].angle = 0 - m_bombs[index].angle;
            m_bombs[index].y = FX32_CONST(52);
        } else if (px > BOMROOM_RIGHT_PEN_X && py > BOMROOM_PEN_BOTTOM_Y) {
            m_bombs[index].angle = 0 - m_bombs[index].angle;
            m_bombs[index].y = FX32_CONST(140);
        } else if (px > BOMROOM_RIGHT_PEN_X && py > BOMROOM_PEN_TOP_Y && py < BOMROOM_PEN_BOTTOM_Y) {
            if (dy1 < dy2) {
                if (dx < dy1) {
                    m_bombs[index].angle = DEG(180) - m_bombs[index].angle;
                    m_bombs[index].x = FX32_CONST(180);
                } else {
                    m_bombs[index].angle = 0 - m_bombs[index].angle;
                    m_bombs[index].y = FX32_CONST(52);
                }
            } else {
                if (dx < dy2) {
                    m_bombs[index].angle = DEG(180) - m_bombs[index].angle;
                    m_bombs[index].x = FX32_CONST(180);
                } else {
                    m_bombs[index].angle = 0 - m_bombs[index].angle;
                    m_bombs[index].y = FX32_CONST(140);
                }
            }
        } else {
            if (py >= BOMROOM_PEN_MID_Y) {
                sy = BOMROOM_RIGHT_PEN_X - px;
            } else {
                dy2 = BOMROOM_PEN_TOP_Y - py;
                sy = BOMROOM_RIGHT_PEN_X - px;
            }
            CoreLib::sqrt((sy * sy + dy2 * dy2));
            ang = (u16)CoreLib::atan2(dy2, sy);
            m_bombs[index].x = (FX32_CONST(0.046875) - FX_MUL(FX_CosIdx(ang >> 4), BOMB_CORNER_PUSH_SCALE))
                    << 12;
            if (py >= BOMROOM_PEN_MID_Y) {
                m_bombs[index].y = (FX32_CONST(0.03125) - FX_MUL(FX_SinIdx(ang >> 4), BOMB_CORNER_PUSH_SCALE))
                        << 12;
            } else {
                m_bombs[index].y
                        = (FX32_CONST(0.015625) - FX_MUL(FX_SinIdx(ang >> 4), BOMB_CORNER_PUSH_SCALE)) << 12;
            }
            a = m_bombs[index].angle;
            if (FX_CosIdx(a >> 4) > 0) {
                m_bombs[index].angle = DEG(180) - a;
            } else {
                m_bombs[index].angle = 0 - a;
            }
        }
    }

    if (px - BOMB_RADIUS >= BOMROOM_LEFT_PEN_X)
        return;
    if (py + BOMB_RADIUS <= BOMROOM_PEN_TOP_Y)
        return;
    if (py - BOMB_RADIUS >= BOMROOM_PEN_BOTTOM_Y)
        return;

    dy2 = BOMROOM_LEFT_PEN_X - px;
    dy1 = py - BOMROOM_PEN_TOP_Y;
    sy = BOMROOM_PEN_BOTTOM_Y - py;
    if (px >= BOMROOM_LEFT_PEN_X && py >= BOMROOM_PEN_TOP_Y && py <= BOMROOM_PEN_BOTTOM_Y) {
        m_bombs[index].angle = DEG(180) - m_bombs[index].angle;
        m_bombs[index].x = FX32_CONST(76);
        return;
    }
    if (px < BOMROOM_LEFT_PEN_X && py < BOMROOM_PEN_TOP_Y) {
        m_bombs[index].angle = 0 - m_bombs[index].angle;
        m_bombs[index].y = FX32_CONST(52);
        return;
    }
    if (px < BOMROOM_LEFT_PEN_X && py > BOMROOM_PEN_BOTTOM_Y) {
        m_bombs[index].angle = 0 - m_bombs[index].angle;
        m_bombs[index].y = FX32_CONST(140);
        return;
    }
    if (px < BOMROOM_LEFT_PEN_X && py > BOMROOM_PEN_TOP_Y && py < BOMROOM_PEN_BOTTOM_Y) {
        if (dy1 < sy) {
            if (dy2 < dy1) {
                m_bombs[index].angle = DEG(180) - m_bombs[index].angle;
                m_bombs[index].x = FX32_CONST(76);
                return;
            }
            m_bombs[index].angle = 0 - m_bombs[index].angle;
            m_bombs[index].y = FX32_CONST(52);
            return;
        }
        if (dy2 < sy) {
            m_bombs[index].angle = DEG(180) - m_bombs[index].angle;
            m_bombs[index].x = FX32_CONST(76);
            return;
        }
        m_bombs[index].angle = 0 - m_bombs[index].angle;
        m_bombs[index].y = FX32_CONST(140);
        return;
    }

    if (py < BOMROOM_PEN_MID_Y) {
        sy = BOMROOM_PEN_TOP_Y - py;
    }
    CoreLib::sqrt((dy2 * dy2 + sy * sy));
    ang = (u16)CoreLib::atan2(sy, dy2);
    m_bombs[index].x = (FX32_CONST(0.015625) - FX_MUL(FX_CosIdx(ang >> 4), BOMB_CORNER_PUSH_SCALE)) << 12;
    if (py >= BOMROOM_PEN_MID_Y) {
        m_bombs[index].y = (FX32_CONST(0.03125) - FX_MUL(FX_SinIdx(ang >> 4), BOMB_CORNER_PUSH_SCALE)) << 12;
    } else {
        m_bombs[index].y = (FX32_CONST(0.015625) - FX_MUL(FX_SinIdx(ang >> 4), BOMB_CORNER_PUSH_SCALE)) << 12;
    }
    a = m_bombs[index].angle;
    if (FX_CosIdx(a >> 4) < 0) {
        m_bombs[index].angle = DEG(180) - a;
    } else {
        m_bombs[index].angle = 0 - a;
    }
}

void dScMgBomroom_c::draw_bombs()
{
    int i;
    for (i = 0; i < BOMROOM_NUM_BOMBS; i++) {
        if (m_bombs[i].visible == 0)
            continue;
        {
            int type = m_bombs[i].type;
            int palette = 1;
            int frame, color;
            unsigned char sprite;
            int state;
            int fy;
            int x, y;
            if (type == BOMB_TYPE_EXPLOSION)
                palette = 0;
            color = m_bombs[i].color;
            frame = m_bombs[i].frame;
            if (color != 0) {
                sprite = s_bomroom_bomb_lit_sprites[type][frame];
            } else {
                sprite = s_bomroom_bomb_sprites[type][frame];
            }
            state = m_bombs[i].state;
            x = m_bombs[i].x >> 12;
            fy = m_bombs[i].y;
            y = fy >> 12;
            if (state == BOMB_MARCH) {
                if (m_bombs[i].substate == BOMB_MARCH_LINED_UP) {
                    y = (fy - m_bg2_y) >> 12;
                }
            }
            mg_render_sprite_both(s_bomroom_bombs_sprites[sprite], x, y, -1, palette);
        }
    }
}

void dScMgBomroom_c::check_color_complete()
{
    int n_colored = 0;
    int n_plain = 0;
    int n_lined = 0;
    int i;

    for (i = 0; i < BOMROOM_NUM_BOMBS; i++) {
        if (m_bombs[i].active != 0) {
            if (m_blast_pen == 1) {
                if (m_bombs[i].color != 0) {
                    int col;
                    int row;
                    m_bombs[i].substate = BOMB_MARCH_TO_LINE;
                    col = n_colored;
                    row = 0;
                    m_bombs[i].march_delay = (unsigned short)(n_lined * 8);
                    while (col >= LINE_COLS_PER_COLOR) {
                        col -= LINE_COLS_PER_COLOR;
                        row++;
                    }
                    m_bombs[i].line_slot = (unsigned char)(row * LINE_SLOTS_PER_ROW + col);
                    n_colored++;
                    n_lined++;
                } else {
                    int col;
                    int row;
                    m_bombs[i].line_slot = (unsigned char)n_plain;
                    m_bombs[i].substate = BOMB_MARCH_TO_LINE;
                    col = n_plain;
                    m_bombs[i].march_delay = (unsigned short)(n_lined * 8);
                    row = 0;
                    while (col >= LINE_COLS_PER_COLOR) {
                        col -= LINE_COLS_PER_COLOR;
                        row++;
                    }
                    m_bombs[i].line_slot
                            = (unsigned char)(row * LINE_SLOTS_PER_ROW + col + LINE_COLS_PER_COLOR);
                    n_plain++;
                    n_lined++;
                }
            } else if (m_blast_pen != 0) {
                m_bombs[i].line_slot = (unsigned char)n_lined;
                m_bombs[i].substate = BOMB_MARCH_TO_LINE;
                m_bombs[i].march_delay = (unsigned short)(n_lined * 8);
                n_lined++;
            } else {
                if (m_win_color == m_bombs[i].color && m_bombs[i].state == BOMB_MARCH) {
                    m_bombs[i].line_slot = (unsigned char)n_lined;
                    m_bombs[i].substate = BOMB_MARCH_TO_LINE;
                    m_bombs[i].march_delay = (unsigned short)(n_lined * 8);
                    n_lined++;
                }
            }
        }
    }
    top_door_open();
}

void dScMgBomroom_c::bomb_march_lined_up(int index)
{ }

void dScMgBomroom_c::bomb_march_to_line(int index)
{
    if (m_bombs[index].march_delay != 0) {
        m_bombs[index].march_delay -= 1;
        if ((s16)m_bombs[index].march_delay < 0)
            m_bombs[index].march_delay = 0;
        return;
    }
    {
        int slot = m_bombs[index].line_slot;
        int row = 0;
        int cur_x, cur_y, target_y, target_x;
        while (slot >= LINE_SLOTS_PER_ROW) {
            slot -= LINE_SLOTS_PER_ROW;
            row++;
        }
        target_x = slot * LINE_SLOT_WIDTH + LINE_X0;
        target_y = row * LINE_ROW_HEIGHT - LINE_Y0;
        cur_x = m_bombs[index].x >> 12;
        cur_y = m_bombs[index].y >> 12;
        if (target_x == cur_x && target_y == cur_y) {
            m_bombs[index].substate = BOMB_MARCH_LINED_UP;
            if (m_bombs[index].color != 0)
                play_bank2_at_screen_x(NCS_SE_MGS_BSTEP_B, m_bombs[index].x);
            else
                play_bank2_at_screen_x(NCS_SE_MGS_BSTPE_R, m_bombs[index].x);
            return;
        }
        if (target_y != cur_y) {
            m_bombs[index].y += m_bombs[index].speed;
            if ((m_bombs[index].y >> 12) >= target_y)
                m_bombs[index].y = target_y << 12;
            return;
        }
        if (target_x > cur_x) {
            m_bombs[index].x += m_bombs[index].speed;
            if (target_x <= (m_bombs[index].x >> 12))
                m_bombs[index].x = target_x << 12;
        } else if (target_x < cur_x) {
            m_bombs[index].x -= m_bombs[index].speed;
            if (target_x >= cur_x)
                m_bombs[index].x = target_x << 12;
        }
    }
}

void dScMgBomroom_c::bomb_march_offscreen(int index)
{ }

void dScMgBomroom_c::bomb_march_exit(int index)
{
    int color, x;
    {
        fx16 cos = FX_CosIdx(m_bombs[index].angle >> 4);
        m_bombs[index].x += FX_MUL(cos, m_bombs[index].speed);
    }
    {
        fx16 sin = FX_SinIdx(m_bombs[index].angle >> 4);
        m_bombs[index].y += FX_MUL(sin, m_bombs[index].speed);
    }
    color = m_bombs[index].color;
    x = m_bombs[index].x >> 12;
    if (color != 0) {
        if (x >= BOMB_EXIT_RIGHT_X) {
            m_bombs[index].substate = BOMB_MARCH_OFFSCREEN;
            m_bombs[index].x = FX32_CONST(128);
            m_bombs[index].y = -FX32_CONST(240);
        }
    } else {
        if (x <= -BOMB_EXIT_LEFT_X) {
            m_bombs[index].substate = BOMB_MARCH_OFFSCREEN;
            m_bombs[index].x = FX32_CONST(128);
            m_bombs[index].y = -FX32_CONST(240);
        }
    }
    pen_gate_open(m_bombs[index].color);
}

void dScMgBomroom_c::bomb_march_to_gate(int index)
{
    int color, x, z, tx, ty;

    tx = (m_bombs[index].color != 0) ? BOMROOM_FIELD_W : 0;
    ty = BOMROOM_PEN_MID_Y;
    tx -= m_bombs[index].x >> 12;
    ty -= m_bombs[index].y >> 12;

    m_bombs[index].angle = CoreLib::atan2(ty, tx);

    {
        fx16 cos = FX_CosIdx(m_bombs[index].angle >> 4);
        m_bombs[index].x += FX_MUL(cos, m_bombs[index].speed);
    }
    {
        fx16 sin = FX_SinIdx(m_bombs[index].angle >> 4);
        m_bombs[index].y += FX_MUL(sin, m_bombs[index].speed);
    }

    color = m_bombs[index].color;
    x = m_bombs[index].x >> 12;
    z = m_bombs[index].y >> 12;
    tx = color ? BOMROOM_FIELD_W : 0;

    if (x <= tx + BOMB_GATE_TOLERANCE && x >= tx - BOMB_GATE_TOLERANCE
        && z <= BOMROOM_PEN_MID_Y + BOMB_GATE_TOLERANCE && z >= BOMROOM_PEN_MID_Y - BOMB_GATE_TOLERANCE) {
        m_bombs[index].substate = 1;
        if (m_bombs[index].color != 0)
            m_bombs[index].angle = 0;
        else
            m_bombs[index].angle = DEG(180);
    }

    pen_gate_open(m_bombs[index].color);
}

extern "C" PMF s_bomroom_bomb_march_table[];
void dScMgBomroom_c::bomb_state_march(int index)
{
    unsigned char state = m_bombs[index].substate;
    (this->*s_bomroom_bomb_march_table[state])(index);
}

void dScMgBomroom_c::bomb_state_in_pen(int idx)
{
    int xv;
    int yv;

    {
        fx16 cos = FX_CosIdx(m_bombs[idx].angle >> 4);
        m_bombs[idx].x += FX_MUL(cos, m_bombs[idx].speed);
    }
    {
        fx16 sin = FX_SinIdx(m_bombs[idx].angle >> 4);
        m_bombs[idx].y += FX_MUL(sin, m_bombs[idx].speed);
    }
    xv = m_bombs[idx].x >> 12;
    yv = m_bombs[idx].y >> 12;
    if (m_bombs[idx].color != 0) {
        if (xv + BOMB_RADIUS > BOMROOM_FIELD_W) {
            m_bombs[idx].angle = DEG(180) - m_bombs[idx].angle;
            m_bombs[idx].x = FX32_CONST(244);
        } else if (xv - BOMB_RADIUS < BOMROOM_RIGHT_PEN_X) {
            m_bombs[idx].angle = DEG(180) - m_bombs[idx].angle;
            m_bombs[idx].x = FX32_CONST(204);
        }
        if (yv + BOMB_RADIUS > BOMROOM_PEN_BOTTOM_Y) {
            m_bombs[idx].angle = -m_bombs[idx].angle;
            m_bombs[idx].y = FX32_CONST(116);
        } else if (yv - BOMB_RADIUS < BOMROOM_PEN_TOP_Y) {
            m_bombs[idx].angle = -m_bombs[idx].angle;
            m_bombs[idx].y = FX32_CONST(76);
        }
    } else {
        if (xv + BOMB_RADIUS > BOMROOM_LEFT_PEN_X) {
            m_bombs[idx].angle = DEG(180) - m_bombs[idx].angle;
            m_bombs[idx].x = FX32_CONST(52);
        } else if (xv - BOMB_RADIUS < 0) {
            m_bombs[idx].angle = DEG(180) - m_bombs[idx].angle;
            m_bombs[idx].x = FX32_CONST(12);
        }
        if (yv + BOMB_RADIUS > BOMROOM_PEN_BOTTOM_Y) {
            m_bombs[idx].angle = -m_bombs[idx].angle;
            m_bombs[idx].y = FX32_CONST(116);
        } else if (yv - BOMB_RADIUS < BOMROOM_PEN_TOP_Y) {
            m_bombs[idx].angle = -m_bombs[idx].angle;
            m_bombs[idx].y = FX32_CONST(76);
        }
    }
}

void dScMgBomroom_c::bomb_state_exploding(int i)
{
    if (m_bombs[i].exploded == 0)
        return;
    if (m_bombs[i].frame != 0)
        return;
    if (m_bombs[i].counter != 1)
        return;
    Audio::play_bank2_2_d(NCS_SE_MGS_BYOYOMI);
    m_dispatch_delay = BOMROOM_BLAST_DELAY;
}

void dScMgBomroom_c::bomb_state_chain_delay(int idx)
{
    if (m_bombs[idx].march_delay != 0) {
        m_bombs[idx].march_delay--;
        if ((s16)m_bombs[idx].march_delay < 0)
            m_bombs[idx].march_delay = 0;
    } else {
        m_bombs[idx].state = BOMB_EXPLODING;
        m_bombs[idx].type = BOMB_TYPE_EXPLOSION;
        m_bombs[idx].frame = 0;
        m_bombs[idx].counter = 0;
    }
}

void dScMgBomroom_c::bomb_state_held(int idx)
{
    if (m_held_color == BOMB_NONE_HELD) {
        m_bombs[idx].state = BOMB_WALK;
        m_bombs[idx].fuse += BOMB_FUSE_REFUND;
        bomb_check_sorted(idx);
        bomb_check_wrong_pen(idx);
    } else {
        int old_x_value = m_bombs[idx].x;
        int old_y_value = m_bombs[idx].y;
        int cx, cy;
        u8 was;
        int t = g_active_player_slot;

        m_bombs[idx].x = (g_touch_info[t].x << 12) - m_bombs[idx].grab_x;
        m_bombs[idx].y = (g_touch_info[t].y << 12) - m_bombs[idx].grab_y;
        cx = old_x_value >> 12;
        cy = old_y_value >> 12;

        bomb_push_apart(idx);

        {
            int t2 = g_active_player_slot;
            m_bombs[idx].x = (g_touch_info[t2].x << 12) - m_bombs[idx].grab_x;
            m_bombs[idx].y = (g_touch_info[t2].y << 12) - m_bombs[idx].grab_y;
        }

        was = m_bombs[idx].over_pen;
        if (m_bombs[idx].color != 0) {
            if (cx > BOMROOM_RIGHT_PEN_X && cy > BOMROOM_PEN_TOP_Y && cy < BOMROOM_PEN_BOTTOM_Y) {
                m_bombs[idx].over_pen = 1;
            } else {
                m_bombs[idx].over_pen = 0;
            }
        } else {
            if (cx < BOMROOM_LEFT_PEN_X && cy > BOMROOM_PEN_TOP_Y && cy < BOMROOM_PEN_BOTTOM_Y) {
                m_bombs[idx].over_pen = 1;
            } else {
                m_bombs[idx].over_pen = 0;
            }
        }

        if (was == 0 && m_bombs[idx].over_pen != 0) {
            play_bank2_at_screen_x(NCS_SE_MGS_BOMEREA, m_bombs[idx].x);
        }

        m_bombs[idx].drag_sound = sound_keep_looping_with_track_params(
                m_bombs[idx].drag_sound,
                NCS_SEQARC_SYSTEM,
                NCS_SE_MGS_BOMDRAG,
                BOMROOM_BOMB_SOUND_TRACK,
                0,
                0,
                screen_x_to_pan(m_bombs[idx].x),
                0
        );
        m_bombs[idx].prev_x = m_bombs[idx].x;
        m_bombs[idx].prev_y = m_bombs[idx].y;
    }
}

void dScMgBomroom_c::bomb_state_walk(int idx)
{
    if (m_bombs[idx].fuse != 0) {
        if (m_fuses_frozen == 0) {
            m_bombs[idx].fuse--;
        }
        if ((short)m_bombs[idx].fuse < 0) {
            m_bombs[idx].fuse = 0;
        }
        if (m_bombs[idx].fuse <= BOMB_FUSE_LOW_FRAMES) {
            m_bombs[idx].type = BOMB_TYPE_FUSE_LOW;
        }
    } else {
        m_bombs[idx].fuse = 0;
        m_bombs[idx].state = BOMB_EXPLODING;
        m_bombs[idx].type = BOMB_TYPE_EXPLOSION;
        m_bombs[idx].frame = 0;
        m_bombs[idx].counter = 0;
        m_bombs[idx].pen = 0;
        m_bombs[idx].exploded = 1;
        on_bomb_exploded(idx);
        return;
    }

    if (m_fuses_frozen != 0) {
        return;
    }

    {
        fx16 cos = FX_CosIdx(m_bombs[idx].angle >> 4);
        m_bombs[idx].x += FX_MUL(cos, m_bombs[idx].speed);
    }
    {
        fx16 sin = FX_SinIdx(m_bombs[idx].angle >> 4);
        m_bombs[idx].y += FX_MUL(sin, m_bombs[idx].speed);
    }
    bomb_push_apart(idx);
    bomb_check_grab(idx);
    m_bombs[idx].prev_x = m_bombs[idx].x;
    m_bombs[idx].prev_y = m_bombs[idx].y;
}

void dScMgBomroom_c::bomb_state_waiting(int i)
{
    if (m_bombs[i].march_delay != 0) {
        m_bombs[i].march_delay--;
    } else {
        m_bombs[i].visible = 1;
        m_bombs[i].type = 1;
        m_bombs[i].state = BOMB_WALK;
    }
}

extern PMF s_bomroom_bomb_state_table[];
void dScMgBomroom_c::update_bombs()
{
    if (g_touch_info[g_active_player_slot].held == 0)
        m_held_color = BOMB_NONE_HELD;
    int i;
    for (i = 0; i < BOMROOM_NUM_BOMBS; i++) {
        u8 flag;
        flag = m_bombs[i].active;
        if (flag != 0) {
            (this->*s_bomroom_bomb_state_table[m_bombs[i].state])(i);
            bomb_animate(i);
        }
    }
}

void dScMgBomroom_c::spawn_bombs()
{
    if (m_spawn_delay != 0) {
        m_spawn_delay--;
        if ((s16)m_spawn_delay < 0)
            m_spawn_delay = 0;
        return;
    }

    int stage = 0;
    if (m_spawn_count >= SPAWN_STAGE_12_AT)
        stage = SPAWN_STAGE_12;
    else if (m_spawn_count >= SPAWN_STAGE_11_AT)
        stage = SPAWN_STAGE_11;
    else if (m_spawn_count >= SPAWN_STAGE_10_AT)
        stage = SPAWN_STAGE_10;
    else if (m_spawn_count >= SPAWN_STAGE_9_AT)
        stage = SPAWN_STAGE_9;
    else if (m_spawn_count >= SPAWN_STAGE_8_AT)
        stage = SPAWN_STAGE_8;
    else if (m_spawn_count >= SPAWN_STAGE_7_AT)
        stage = SPAWN_STAGE_7;
    else if (m_spawn_count >= SPAWN_STAGE_6_AT)
        stage = SPAWN_STAGE_6;
    else if (m_spawn_count >= SPAWN_STAGE_5_AT)
        stage = SPAWN_STAGE_5;
    else if (m_spawn_count >= SPAWN_STAGE_4_AT)
        stage = SPAWN_STAGE_4;
    else if (m_spawn_count >= SPAWN_STAGE_3_AT)
        stage = SPAWN_STAGE_3;
    else if (m_spawn_count >= SPAWN_STAGE_2_AT)
        stage = SPAWN_STAGE_2;
    else if (m_spawn_count >= SPAWN_STAGE_1_AT)
        stage = 1;

    int count = 1;
    int step = 0;
    if (stage >= SPAWN_STAGE_5)
        count = SPAWN_TWO;
    if (stage == SPAWN_STAGE_9)
        count = 1;
    int hatch = 0;
    if (stage == SPAWN_STAGE_7) {
        count = SPAWN_TWO;
        hatch = (m_spawn_hatch_flip & 1) + 1;
        m_spawn_hatch_flip ^= 1;
        step = SPAWN_WIDE_STEP;
    }
    if (stage == SPAWN_STAGE_8) {
        int bit = m_spawn_hatch_flip & 1;
        count = bit + SPAWN_TWO;
        m_spawn_hatch_flip ^= 1;
        hatch = bit + 1;
        if (count == SPAWN_TWO)
            step = SPAWN_WIDE_STEP;
        else
            step = SPAWN_NARROW_STEP;
    }
    if (stage == SPAWN_STAGE_10) {
        count = SPAWN_STAGE_10_COUNT;
        step = SPAWN_WIDE_STEP;
    }
    if (stage == SPAWN_STAGE_11) {
        count = SPAWN_STAGE_11_COUNT;
        hatch = (m_spawn_hatch_flip & 1) + 1;
        m_spawn_hatch_flip ^= 1;
        step = SPAWN_NARROW_STEP;
    }
    if (stage >= SPAWN_STAGE_12) {
        count = SPAWN_STAGE_12_COUNT;
        step = SPAWN_NARROW_STEP;
    }

    for (int i = 0; i < count; i++) {
        for (int j = 0; j < BOMROOM_NUM_BOMBS; j++) {
            if (m_bombs[j].active == 0) {
                m_bombs[j].active = 1;
                m_bombs[j].state = BOMB_WAITING;
                m_bombs[j].substate = 0;
                m_bombs[j].line_slot = 0;
                m_bombs[j].exploded = 0;
                m_bombs[j].x = FX32_CONST(128);
                m_bombs[j].march_delay = SPAWN_MARCH_DELAY;
                m_bombs[j].fuse = BOMB_FUSE_FRAMES;

                u32 rnd = random_int_internal(&g_minigame_rng.value);
                m_bombs[j].color = (((rnd >> 16) & BOMROOM_RAND_MASK) * 2) >> 15;
                m_bombs[j].speed = BOMB_WALK_SPEED;
                m_bombs[j].drag_sound = 0;
                if (stage == 0) {
                    m_bombs[j].color = 1;
                    hatch_panel_activate(0);
                }
                if (stage <= 1) {
                    m_bombs[j].angle = (BOMROOM_RAND(SPAWN_JITTER_STEPS) << 12) + SPAWN_TOP_ANGLE;
                    m_bombs[j].y = 0;
                } else if (hatch != 0) {
                    if (hatch == 1) {
                        m_bombs[j].angle = step * i + SPAWN_TOP_ANGLE;
                        m_bombs[j].y = 0;
                        hatch_panel_activate(0);
                    } else {
                        m_bombs[j].angle = step * i + SPAWN_BOTTOM_ANGLE;
                        m_bombs[j].y = FX32_CONST(184);
                        hatch_panel_activate(1);
                    }
                } else if (m_spawn_count & 1) {
                    if (step != 0)
                        m_bombs[j].angle = step * (i >> 1) + SPAWN_TOP_ANGLE_ODD;
                    else
                        m_bombs[j].angle = (BOMROOM_RAND(SPAWN_JITTER_STEPS) << 12) + SPAWN_TOP_ANGLE;
                    m_bombs[j].y = 0;
                    hatch_panel_activate(0);
                } else {
                    if (step != 0)
                        m_bombs[j].angle = step * (i >> 1) + SPAWN_BOTTOM_ANGLE_ODD;
                    else
                        m_bombs[j].angle = (BOMROOM_RAND(SPAWN_JITTER_STEPS) << 12) + SPAWN_BOTTOM_ANGLE;
                    m_bombs[j].y = FX32_CONST(184);
                    hatch_panel_activate(1);
                }
                m_spawn_count++;
                break;
            }
        }
    }
    m_spawn_delay = s_bomroom_spawn_delays[stage];
}

void dScMgBomroom_c::hide_exploded_bombs()
{
    int i;
    for (i = 0; i < BOMROOM_NUM_BOMBS; i++) {
        if (m_bombs[i].active != 0) {
            if (m_bombs[i].state == BOMB_MARCH)
                m_bombs[i].visible = 0;
        }
    }
}

void dScMgBomroom_c::clear_bombs()
{
    int i;
    for (i = 0; i < BOMROOM_NUM_BOMBS; i++) {
        m_bombs[i].x = 0;
        m_bombs[i].y = 0;
        m_bombs[i].grab_x = 0;
        m_bombs[i].grab_y = 0;
        m_bombs[i].speed = 0;
        m_bombs[i].unused_x = 0;
        m_bombs[i].unused_y = 0;
        m_bombs[i].prev_x = 0;
        m_bombs[i].prev_y = 0;
        m_bombs[i].sound = 0;
        m_bombs[i].drag_sound = 0;
        m_bombs[i].angle = 0;
        m_bombs[i].counter = 0;
        m_bombs[i].march_delay = 0;
        m_bombs[i].fuse = 0;
        m_bombs[i].type = 0;
        m_bombs[i].frame = 0;
        m_bombs[i].color = 0;
        m_bombs[i].state = BOMB_WAITING;
        m_bombs[i].active = 0;
        m_bombs[i].substate = 0;
        m_bombs[i].visible = 0;
        m_bombs[i].pen = 0;
        m_bombs[i].line_slot = 0;
        m_bombs[i].exploded = 0;
    }
}

void dScMgBomroom_c::round_end_finish()
{
    int j;

    update_bombs();

    if (m_state_timer != 0) {
        (m_state_timer)--;
        if ((s16)m_state_timer < 0)
            m_state_timer = 0;
        return;
    }

    for (j = 0; j < BOMROOM_NUM_BOMBS; j++) {
        if (m_bombs[j].active == BOMB_ACTIVE_COUNTED) {
            if (m_bombs[j].state == BOMB_MARCH && m_bombs[j].substate == BOMB_MARCH_LINED_UP) {
                m_bombs[j].active = 0;
                m_bombs[j].visible = 0;
            }
        }
    }

    if (m_blast_pen != 0) {
        m_state_timer = BOMROOM_BLAST_DELAY;
        m_scene_state = ROUND_GAME_OVER;
        m_sub_state = 0;
        mg_submit_score(m_tally_count + mg_get_submitted_score());
    } else {
        mg_submit_score(m_tally_count + mg_get_submitted_score());
        m_scene_state = ROUND_PLAY;
        m_sub_state = 0;
        m_blast_pen = 0;
        m_fuses_frozen = 0;
    }
    m_show_tally = 0;
    m_tally_count = 0;
    set_bg0_offset(0, 0);
}

void dScMgBomroom_c::round_end_tally()
{
    int found;
    int j;

    update_bombs();

    if (m_state_timer != 0) {
        (m_state_timer)--;
        if ((s16)m_state_timer > 0)
            return;
        m_state_timer = 0;
        m_tally_delay = BOMROOM_TALLY_DELAY;
        if (any_bomb_marching() != 0) {
            m_bg2_state = BG2_LIFT_RAISE;
            Audio::play_bank2_2_d(NCS_SE_MGS_ELEVAT0);
        }
        return;
    }

    if (m_tally_delay != 0) {
        (m_tally_delay)--;
        return;
    }

    found = 0;
    j = 0;
    do {
        if (m_bombs[j].active == 1 && m_bombs[j].state == BOMB_MARCH
            && m_bombs[j].substate == BOMB_MARCH_LINED_UP)
            found = j + 1;
        j++;
    } while (j < BOMROOM_NUM_BOMBS);

    (m_tally_tick)++;
    if (m_tally_tick < BOMROOM_TALLY_TICKS)
        return;

    if (found != 0) {
        m_bombs[found - 1].active = BOMB_ACTIVE_COUNTED;
        m_tally_tick = 0;
        (m_tally_count)++;
        Audio::play_bank2_2_d(NCS_SE_MGS_TOUCH2);
    } else {
        m_tally_tick = 0;
        m_state_timer = BOMROOM_TALLY_END_DELAY;
        m_sub_state = ROUND_END_FINISH;
    }
}

int dScMgBomroom_c::any_bomb_marching()
{
    int i;
    i = 0;
    do {
        if (m_bombs[i].active == 1 && m_bombs[i].state == BOMB_MARCH)
            return 1;
        i++;
    } while (i < BOMROOM_NUM_BOMBS);
    return 0;
}

void dScMgBomroom_c::round_end_wait_lined_up()
{
    update_bombs();
    int c4 = 0;
    int c2 = 0;
    int i = 0;
    do {
        if (m_bombs[i].active != 0 && m_bombs[i].state == BOMB_MARCH) {
            unsigned char v = m_bombs[i].substate;
            if (v != BOMB_MARCH_OFFSCREEN)
                c2++;
            if (v != BOMB_MARCH_LINED_UP)
                c4++;
        }
        i++;
    } while (i < BOMROOM_NUM_BOMBS);
    if (c2 == 0 && m_bg2_state == BG2_LIFT_IDLE) {
        check_color_complete();
    }
    if (c4 != 0)
        return;
    top_door_close();
    m_state_timer = BOMROOM_LINEUP_DELAY;
    m_sub_state = ROUND_END_TALLY;
    m_show_tally = 1;
}

void dScMgBomroom_c::round_end_start_march()
{
    int flag;
    int count;
    int i;

    update_bombs();

    if (m_state_timer != 0) {
        (m_state_timer)--;
        if ((s16)m_state_timer < 0)
            m_state_timer = 0;
        return;
    }

    if (m_blast_pen != 0) {
        flag = 0;
        count = 0;
        i = 0;
        do {
            if (m_bombs[i].active != 0 && m_bombs[i].state != BOMB_MARCH) {
                m_bombs[i].state = BOMB_MARCH;
                m_bombs[i].substate = 0;
                m_bombs[i].speed = FX32_CONST(4);
                if (m_bombs[i].color != 0)
                    flag = 1;
                count++;
            }
            i++;
        } while (i < BOMROOM_NUM_BOMBS);
        if (count != 0) {
            Audio::play_bank2_2_d(NCS_SE_MGS_BWHIST);
            if (m_blast_pen == 1) {
                pen_gate_open(0);
                pen_gate_open(1);
            } else {
                pen_gate_open(flag);
            }
        }
    } else {
        i = 0;
        do {
            if (m_bombs[i].active != 0 && m_bombs[i].state == BOMB_IN_PEN) {
                if (m_win_color == m_bombs[i].color) {
                    m_bombs[i].state = BOMB_MARCH;
                    m_bombs[i].substate = 0;
                    m_bombs[i].speed = FX32_CONST(4);
                }
            }
            i++;
        } while (i < BOMROOM_NUM_BOMBS);
        Audio::play_bank2_2_d(NCS_SE_MGS_BWHIST);
        pen_gate_open(m_win_color);
    }
    m_sub_state = 1;
}

void dScMgBomroom_c::round_state_game_over()
{
    if (m_state_timer == 0)
        return;
    m_state_timer -= 1;
    if ((s16)m_state_timer > 0)
        return;
    m_state_timer = 0;
    mg_set_shared_state(MG_STATE_RESULTS);
    m_prompt_enabled = 0;
}

extern "C" pm_fv s_bomroom_round_end_table[];
void dScMgBomroom_c::round_state_end()
{
    (this->*s_bomroom_round_end_table[m_sub_state])();
    hatch_panel_update_all();
    pen_gate_update_all();
    top_door_update();
}

void dScMgBomroom_c::round_state_play()
{
    hatch_panel_update_all();
    spawn_bombs();
    update_bombs();
    count_sorted_bombs();
}

void dScMgBomroom_c::round_state_start()
{
    if (m_prompt_blink_count == 0) {
        m_prompt_enabled = 1;
        m_prompt_blink_count = 1;
        m_prompt_blink_timer = 0;
    }
    m_scene_state = ROUND_PLAY;
}

void dScMgBomroom_c::round_state_setup()
{
    hatch_panel_show_all();
    pen_gate_show_all();
    top_door_show();
    m_scene_state = ROUND_STEP_START;
}

void dScMgBomroom_c::reset_round()
{
    clear_bombs();
    m_spawn_delay = 0;
    m_unused_timer_a = 0;
    m_unused_timer_b = 0;
    m_held_color = BOMB_NONE_HELD;
    m_unused_flag = 0;
    m_tally_tick = 0;
    m_blast_pen = 0;
    m_spawn_count = 0;
    m_dispatch_delay = 0;
    m_show_tally = 0;
    m_fuses_frozen = 0;
    m_spawn_hatch_flip = 0;
    mg_submit_score(0);
    hatch_panel_hide_all();
    pen_gate_hide_all();
    top_door_hide();
    marker_hide_all();
    reset_bg2_lift();
    set_round_over();
}

void dScMgBomroom_c::start_round(int)
{
    reset_round();
    m_tally_count = 0;
    m_scene_state = ROUND_SETUP;
    G2_SetBlendAlpha(1, BOMROOM_BLEND_PLANE2, BOMROOM_BLEND_EV1, BOMROOM_BLEND_EV2);
    set_bg0_offset(0, 0);
}

s32 dScMgBomroom_c::render()
{
    bomroom_draw_score();
    pen_gate_draw_all();
    top_door_draw();
    draw_remaining();
    draw_bombs();
    hatch_panel_draw_all();
    marker_draw_all();
    draw_round_over();
    return 1;
}

extern "C" pm_fv s_bomroom_round_state_table[];
s32 dScMgBomroom_c::behavior()
{
    if (m_dispatch_delay != 0) {
        m_dispatch_delay--;
        if ((s16)m_dispatch_delay <= 0)
            m_dispatch_delay = 0;
    } else {
        (this->*s_bomroom_round_state_table[m_scene_state])();
        marker_update_all();
        update_bg2_lift();
    }
    return 1;
}

s32 dScMgBomroom_c::init_resources()
{
    char* b;

    volatile u16 fill;
    void* f;
    void* arc;

    g_main_screen_layers |= DISPLAY_LAYER_BG3;
    G2_SetBG3Priority(BOMROOM_BG3_PRIORITY_MAIN);
    G2_SetBG3ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9000, GX_BG_CHARBASE_0x10000
    );

    f = load_file(ASSET_D_2D_MG_BG_BOMROOM_NCG_BIN);
    decompress_lz16(f, (void*)((int)G2_GetBG3CharPtr() + BOMROOM_BG3_CHAR_OFFSET));
    deallocate(f);

    f = load_file(ASSET_D_2D_MG_BG_BOMROOM_NCL_BIN);
    GX_LoadBGPltt(f, BOMROOM_BG_PLTT_OFFSET, BOMROOM_BG_PLTT_BYTES);
    deallocate(f);

    f = load_file(ASSET_D_2D_MG_BG_BOMROOM_UP_NSC_BIN);
    GX_LoadBG3Scr(f, 0, BOMROOM_SCREEN_BYTES);
    deallocate(f);

    g_main_screen_layers |= DISPLAY_LAYER_BG2;
    G2_SetBG2Priority(1);
    G2_SetBG2ControlText(
            GX_BG_SCRSIZE_TEXT_256x512, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xa000, GX_BG_CHARBASE_0x10000
    );

    f = load_file(ASSET_D_2D_ELEVATOR_NSC_BIN);
    b = (char*)G2_GetBG2ScrPtr();
    fill = BOMROOM_ELEVATOR_FILL;
    MI_CpuFill16(b, fill, BOMROOM_ELEVATOR_FILL_BYTES);
    GX_LoadBG2Scr(f, 0, BOMROOM_SCREEN_BYTES);
    deallocate(f);

    g_main_screen_layers |= DISPLAY_LAYER_BG0;
    G2_SetBG0Priority(0);
    G2_SetBG0Control(
            GX_BG_SCRSIZE_TEXT_512x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE_0xb000,
            GX_BG_CHARBASE_0x10000,
            GX_BG_EXTPLTT_01
    );

    f = load_file(ASSET_D_2D_BLUE_SHADOW_NSC_BIN);
    GX_LoadBG0Scr(f, 0, BOMROOM_SCREEN_BYTES);
    deallocate(f);

    f = load_file(ASSET_D_2D_LIGHT_UP_NSC_BIN);
    GX_LoadBG0Scr(f, BOMROOM_SCREEN_BYTES, BOMROOM_SCREEN_BYTES);
    deallocate(f);

    G2_SetBlendAlpha(1, BOMROOM_BLEND_PLANE2, BOMROOM_BLEND_EV1, BOMROOM_BLEND_EV2);

    arc = load_file(ASSET_D_2D_MG_BOMROOM_NCG_BIN);
    f = load_file(ASSET_D_2D_MG_BOMROOM_NCL_BIN);
    decompress_lz16(arc, G2_GetOBJCharPtr());
    GX_LoadOBJPltt(f, 0, BOMROOM_OBJ_PLTT_BYTES);

    g_sub_screen_layers |= DISPLAY_LAYER_BG3;
    G2S_SetBG3Priority(1);
    G2S_SetBG3ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x1000, GX_BG_CHARBASE_0x10000
    );

    {
        void* f7 = load_file(ASSET_D_2D_MG_BG_BOMROOM_NCG_BIN);
        decompress_lz16(f7, (char*)G2S_GetBG3CharPtr() + BOMROOM_BG3_CHAR_OFFSET);
        deallocate(f7);

        f7 = load_file(ASSET_D_2D_MG_BG_BOMROOM_NCL_BIN);
        GXS_LoadBGPltt(f7, BOMROOM_BG_PLTT_OFFSET, BOMROOM_BG_PLTT_BYTES);
        deallocate(f7);

        f7 = load_file(ASSET_D_2D_MG_BG_BOMROOM_DOWN_NSC_BIN);
        GXS_LoadBG3Scr(f7, 0, BOMROOM_SCREEN_BYTES);
        deallocate(f7);

        decompress_lz16(arc, G2S_GetOBJCharPtr());
        GXS_LoadOBJPltt(f, 0, BOMROOM_OBJ_PLTT_BYTES);
        deallocate(arc);
        deallocate(f);
    }

    reset_round();
    hatch_panel_show_all();
    pen_gate_show_all();
    top_door_show();
    m_scene_state = ROUND_STEP_START;
    m_tally_count = 0;
    mg_set_top_screen_y_offset(BOMROOM_TOP_SCREEN_Y_OFFSET);
    mg_submit_score(0);
    return 1;
}

void* d_sc_mg_bomroom_c_class_init()
{
    return new dScMgBomroom_c;
}

BaseSpawnInfo<void> g_profile_mg_bomroom = { d_sc_mg_bomroom_c_class_init, 0x172, 0x172 };

extern "C" pm_fv s_bomroom_round_state_table[5] = {
    &dScMgBomroom_c::round_state_setup,     &dScMgBomroom_c::round_state_start,
    &dScMgBomroom_c::round_state_play,      &dScMgBomroom_c::round_state_end,
    &dScMgBomroom_c::round_state_game_over,
};
extern "C" pm_fv s_bomroom_round_end_table[4] = {
    &dScMgBomroom_c::round_end_start_march,
    &dScMgBomroom_c::round_end_wait_lined_up,
    &dScMgBomroom_c::round_end_tally,
    &dScMgBomroom_c::round_end_finish,
};
PMF s_bomroom_bomb_state_table[7] = {
    &dScMgBomroom_c::bomb_state_waiting,   &dScMgBomroom_c::bomb_state_walk,
    &dScMgBomroom_c::bomb_state_held,      &dScMgBomroom_c::bomb_state_chain_delay,
    &dScMgBomroom_c::bomb_state_exploding, &dScMgBomroom_c::bomb_state_in_pen,
    &dScMgBomroom_c::bomb_state_march,
};
extern "C" PMF s_bomroom_bomb_march_table[5] = {
    &dScMgBomroom_c::bomb_march_to_gate,   &dScMgBomroom_c::bomb_march_exit,
    &dScMgBomroom_c::bomb_march_offscreen, &dScMgBomroom_c::bomb_march_to_line,
    &dScMgBomroom_c::bomb_march_lined_up,
};
extern "C" PMF s_bomroom_hatch_panel_state_table[4] = {
    &dScMgBomroom_c::hatch_panel_state_idle,
    &dScMgBomroom_c::hatch_panel_state_animate,
    &dScMgBomroom_c::hatch_panel_state_held,
    &dScMgBomroom_c::hatch_panel_state_revert,
};
extern "C" PMF s_bomroom_pen_gate_state_table[4] = {
    &dScMgBomroom_c::pen_gate_state_shut,
    &dScMgBomroom_c::pen_gate_state_opening,
    &dScMgBomroom_c::pen_gate_state_hold,
    &dScMgBomroom_c::pen_gate_state_closing,
};
extern "C" PMF s_bomroom_top_door_state_table[4] = {
    &dScMgBomroom_c::top_door_state_shut,
    &dScMgBomroom_c::top_door_state_opening,
    &dScMgBomroom_c::top_door_state_open,
    &dScMgBomroom_c::top_door_state_closing,
};

int s_card_select_locked[3];
