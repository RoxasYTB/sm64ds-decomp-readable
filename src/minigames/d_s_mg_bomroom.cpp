//cpp
/* Bob-omb sorting minigame. Each bomb is one of two colors; a stylus
 * grab carries it by the offset at the touch. Its own pen settles it;
 * the wrong pen explodes it, which knocks that pen's settled bombs and the
 * loose ones back into play. When 40 bombs of one color are settled the
 * round ends, and mWinColor records the color.
 *
 * A bomb is sorted once dropped in its pen: x under 0x40 or over 0xc0, y
 * between 0x40 and 0x80.
 */

// leftovers: the roaming steps read the table into a block-scoped fx16
// before FX_MUL: FX_CosIdx inside the FX_MUL argument swaps the table and
// speed registers.

#define BOMROOM_BOMB_SOUND_TRACK 4 /* track of the bombs' looping smoke and drag sounds */

#include "dScMgBomroom_c.h"
#include "OamAttr.h"
#include "nitro/hw/registers.h"
#include "types.h"
#include "nitro/gx/gx_load.h"
#include "cstd.h"
#include "decl_common.h"
#include "LevelRng.h"
#include "math/CalcLib.h"
#include "Sound.h"
#include "nitro/gx/g2.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "nitro/gx/gx_bgcnt.h"
#include "PlayerInput.h"
#include "nitro/mi/memory.h"
#include "SpawnInfo.h"
#include "sound_data.h"

/* UpdateBg2Lift's state (mBg2State): idle, raising BG2, holding then lowering it */
#define BG2_LIFT_IDLE  0
#define BG2_LIFT_RAISE 1
#define BG2_LIFT_HOLD  2

/* Table sizes (the arrays are in dScMgBomroom_c.h). */
#define BOMROOM_NUM_BOMBS         112
#define BOMROOM_NUM_MARKERS       2
#define BOMROOM_NUM_PEN_GATES     2
#define BOMROOM_NUM_HATCH_PANELS  2
#define BOMROOM_MAX_LEVEL         9998

/* Field layout, px. Bombs bounce inside BOMROOM_FIELD_W x BOMROOM_FIELD_H;
 * the right pen (colored bombs) starts at x = BOMROOM_RIGHT_PEN_X, the left
 * pen (plain bombs) ends at x = BOMROOM_LEFT_PEN_X; both span y from
 * BOMROOM_PEN_TOP_Y to BOMROOM_PEN_BOTTOM_Y. */
#define BOMROOM_FIELD_W        0x100
#define BOMROOM_FIELD_H        0xb8
#define BOMROOM_RIGHT_PEN_X    0xc0
#define BOMROOM_LEFT_PEN_X     0x40
#define BOMROOM_PEN_TOP_Y      0x40
#define BOMROOM_PEN_BOTTOM_Y   0x80
#define BOMROOM_PEN_MID_Y      0x60
#define BOMB_RADIUS            12
#define BOMB_GATE_TOLERANCE    2 /* px around the gate position */
#define BOMB_CORNER_PUSH_SCALE 0xf /* raw multiplier on the cos/sin of the push-out angle */
#define BOMB_GRAB_HALF_WIDTH   0xc
#define BOMB_GRAB_HALF_HEIGHT  0xf
#define BOMB_EXIT_RIGHT_X      0x110
#define BOMB_EXIT_LEFT_X       0x10

#define BOMROOM_ROUND_OVER_X   128
#define BOMROOM_ROUND_OVER_Y   192
#define BOMROOM_TALLY_X        0x80
#define BOMROOM_TALLY_Y        0xc
#define BOMROOM_SORT_TARGET    0x28 /* bombs sorted into one pen that end the round */
#define BOMROOM_BLAST_DELAY    96
#define BOMROOM_TALLY_DELAY    16
#define BOMROOM_TALLY_TICKS    4
#define BOMROOM_TALLY_END_DELAY 64
#define BOMROOM_LINEUP_DELAY   16
#define BOMROOM_RAND_MASK      0x7fff /* RandomIntInternal gives 15 usable bits */

/* BG2 lift. */
#define BG2_LIFT_SPEED         FX32_CONST(3)
#define BG2_LIFT_TOP           0xc0

/* Markers, doors, gates, hatches. */
#define MARKER_TICKS               4
#define MARKER_FRAME_MASK          3
#define TOP_DOOR_TICKS             3
#define TOP_DOOR_LAST_FRAME        4
#define PEN_GATE_SPRITES_PER_COLOR 5
#define PEN_GATE_CLOSE_TICKS       4
#define PEN_GATE_OPEN_TICKS        5
#define PEN_GATE_LAST_LEVEL        4
#define PEN_GATE_HOLD_FRAMES       32
#define BG0_GATE_OPEN_X            0x100 /* BG0 scroll x while a pen gate is open */
#define HATCH_REVERT_TICKS         3
#define HATCH_ANIMATE_TICKS        5
#define HATCH_LAST_LEVEL           4
#define HATCH_NUDGE_LEVEL_1        2 /* levels at which the marker is nudged down 8 px */
#define HATCH_NUDGE_LEVEL_2        4
#define HATCH_MARKER_SHOW_LEVEL    3

/* mBombs[].type: which animation set the bomb plays. */
#define BOMB_TYPE_FUSE_LOW   2 /* fuse in its last BOMB_FUSE_LOW_FRAMES */
#define BOMB_TYPE_EXPLOSION  3
#define BOMB_PEN_RIGHT       2 /* mBombs[].pen: wrong-pen blast by a plain bomb */
#define BOMB_ACTIVE_COUNTED  2 /* mBombs[].active: lined up and already tallied */
#define BOMB_NONE_HELD       0xff /* mHeldColor with no bomb held */
#define BOMB_WALK_SPEED     0x999
#define BOMB_FUSE_FRAMES    0x200
#define BOMB_FUSE_LOW_FRAMES 0x40
#define BOMB_FUSE_REFUND    0x40 /* added back when a held bomb is let go */
#define BOMB_CHAIN_DELAY_FRAMES 32

/* mBombs[].substate while state is BOMB_MARCH (rows of sBombMarchStateTable). */
#define BOMB_MARCH_OFFSCREEN 2
#define BOMB_MARCH_TO_LINE   3
#define BOMB_MARCH_LINED_UP  4

/* mSubState while mSceneState is ROUND_END (rows of the round-end table). */
#define ROUND_END_TALLY  2
#define ROUND_END_FINISH 3

/* Lined-up bombs sit on a grid: LINE_SLOTS_PER_ROW slots per row, colored
 * bombs in the first LINE_COLS_PER_COLOR, plain ones in the next. */
#define LINE_COLS_PER_COLOR 5
#define LINE_SLOTS_PER_ROW  10
#define LINE_SLOT_WIDTH     16
#define LINE_X0             0x38
#define LINE_ROW_HEIGHT     20
#define LINE_Y0             0xc0

/* SpawnBombs: stages are entered when mSpawnCount reaches SPAWN_STAGE_n_AT. */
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
#define SPAWN_STAGE_7  7  /* pairs from alternating hatches */
#define SPAWN_STAGE_8  8  /* two or three from alternating hatches */
#define SPAWN_STAGE_9  9  /* back to one at a time */
#define SPAWN_STAGE_10 10 /* four at once */
#define SPAWN_STAGE_11 11 /* three from alternating hatches */
#define SPAWN_STAGE_12 12 /* six at once */
#define SPAWN_TWO               2 /* bombs per spawn from stage 5 */
#define SPAWN_STAGE_10_COUNT    4
#define SPAWN_STAGE_11_COUNT    3
#define SPAWN_STAGE_12_COUNT    6
#define SPAWN_WIDE_STEP         0x3000 /* angle between simultaneous bombs */
#define SPAWN_NARROW_STEP       0x1800
#define SPAWN_JITTER_STEPS      4 /* random heading offsets of 0x1000 each */
#define SPAWN_MARCH_DELAY       4
#define SPAWN_TOP_ANGLE         0x2000 /* base heading for bombs dropped from the top */
#define SPAWN_BOTTOM_ANGLE      0xa000 /* ... and from the bottom */
#define SPAWN_TOP_ANGLE_ODD     0x2800
#define SPAWN_BOTTOM_ANGLE_ODD  0xa800

/* Screen setup. */
#define BOMROOM_BLEND_PLANE2       0x1c
#define BOMROOM_BLEND_EV1          4
#define BOMROOM_BLEND_EV2          3
#define BOMROOM_BG3_PRIORITY_MAIN  2
#define BOMROOM_BG3_CHAR_OFFSET    0x4000
#define BOMROOM_BG_PLTT_OFFSET     0x180
#define BOMROOM_BG_PLTT_BYTES      0x80
#define BOMROOM_SCREEN_BYTES       0x800 /* one 32x32 BG screen */
#define BOMROOM_ELEVATOR_FILL      0xf23f /* tile entry the elevator BG2 is filled with */
#define BOMROOM_ELEVATOR_FILL_BYTES 0x1000
#define BOMROOM_OBJ_PLTT_BYTES     0x100
#define BOMROOM_TOP_SCREEN_Y_OFFSET 0x20

/* Indices into sBomroomTopDoorStateTable, named after the state each row runs. */
#define TOP_DOOR_SHUT    0
#define TOP_DOOR_OPENING 1
#define TOP_DOOR_OPEN    2
#define TOP_DOOR_CLOSING 3


/* Indices into sBomroomPenGateStateTable, named after the state each row runs. */
#define PEN_GATE_SHUT    0
#define PEN_GATE_OPENING 1
#define PEN_GATE_HOLD    2
#define PEN_GATE_CLOSING 3


/* Indices into sBomroomHatchPanelStateTable, named after the state each row runs. */
#define HATCH_IDLE    0
#define HATCH_ANIMATE 1
#define HATCH_HELD    2
#define HATCH_REVERT  3


/* Indices into sBomroomBombStateTable, named after the state each row runs. */
#define BOMB_WAITING     0
#define BOMB_WALK        1
#define BOMB_HELD        2
#define BOMB_CHAIN_DELAY 3
#define BOMB_EXPLODING   4
#define BOMB_IN_PEN      5
#define BOMB_MARCH       6


/* Indices into sBomroomRoundStateTable, named after the state each row runs. */
#define ROUND_SETUP     0
#define ROUND_START     1
#define ROUND_PLAY      2
#define ROUND_END       3
#define ROUND_GAME_OVER 4


extern "C" {
extern void Hud_RenderSprite(OamAttr *a0, int a1, int a2, int a3, int a4);
OamAttr sBomroomPenGateSprite0[5] = {
    {0x8000, 0x01fd, 0x101a, 0x0000}, {0x80f0, 0x01fd, 0x101a, 0x0000},
    {0x0010, 0x01fd, 0x105a, 0x0000}, {0x0018, 0x01fd, 0x105a, 0x0000},
    {0x0020, 0x01fd, 0x101b, 0xffff},
};
OamAttr sBomroomPenGateSprite1[10] = {
    {0x00ef, 0x4000, 0x1094, 0x0000}, {0x80ef, 0x0010, 0x1096, 0x0000},
    {0x40ff, 0x0000, 0x10d4, 0x0000}, {0x00ff, 0x0010, 0x10d6, 0x0000},
    {0x0017, 0x4000, 0x10d7, 0x0000}, {0x8017, 0x0010, 0x10d9, 0x0000},
    {0x4007, 0x0000, 0x10f4, 0x0000}, {0x0007, 0x0010, 0x10f6, 0x0000},
    {0x400f, 0x0000, 0x10b7, 0x0000}, {0x000f, 0x0010, 0x10b9, 0xffff},
};
OamAttr sBomroomPenGateSprite2[8] = {
    {0x000f, 0x4000, 0x1014, 0x0000}, {0x800f, 0x0010, 0x1016, 0x0000},
    {0x401f, 0x0000, 0x1054, 0x0000}, {0x001f, 0x0010, 0x1056, 0x0000},
    {0x00ef, 0x4000, 0x1014, 0x0000}, {0x80ef, 0x0010, 0x1016, 0x0000},
    {0x40ff, 0x0000, 0x1054, 0x0000}, {0x00ff, 0x0010, 0x1056, 0xffff},
};
OamAttr sBomroomPenGateSprite3[4] = {
    {0x800f, 0x8000, 0x1017, 0x0000},
    {0x800f, 0x4010, 0x1019, 0x0000},
    {0x80e7, 0x8000, 0x1097, 0x0000},
    {0x80e7, 0x4010, 0x1099, 0xffff},
};
OamAttr sBomroomPenGateSprite4[8] = {
    {0x8010, 0x01fd, 0x101a, 0x0000}, {0x80e0, 0x01fd, 0x101a, 0x0000},
    {0x0000, 0x01fd, 0x101b, 0x0000}, {0x0030, 0x01fd, 0x101b, 0x0000},
    {0x00f0, 0x01fd, 0x105a, 0x0000}, {0x00f8, 0x01fd, 0x105a, 0x0000},
    {0x0020, 0x01fd, 0x105a, 0x0000}, {0x0028, 0x01fd, 0x105a, 0xffff},
};
OamAttr sBomroomPenGateSprite5[5] = {
    {0x8000, 0x01fb, 0x101a, 0x0000}, {0x0010, 0x01fb, 0x105a, 0x0000},
    {0x0018, 0x01fb, 0x105a, 0x0000}, {0x0020, 0x01fb, 0x101b, 0x0000},
    {0x80f0, 0x01fb, 0x101a, 0xffff},
};
OamAttr sBomroomPenGateSprite6[6] = {
    {0x80ef, 0x91f0, 0x1094, 0x0000}, {0x80ef, 0x51e8, 0x1096, 0x0000},
    {0x000f, 0x51f0, 0x10b7, 0x0000}, {0x800f, 0x11e8, 0x10b9, 0x0000},
    {0x401f, 0x11f0, 0x10f7, 0x0000}, {0x001f, 0x11e8, 0x10f9, 0xffff},
};
OamAttr sBomroomPenGateSprite7[8] = {
    {0x000f, 0x51f0, 0x1014, 0x0000}, {0x800f, 0x11e8, 0x1016, 0x0000},
    {0x401f, 0x11f0, 0x1054, 0x0000}, {0x001f, 0x11e8, 0x1056, 0x0000},
    {0x00ef, 0x51f0, 0x1014, 0x0000}, {0x80ef, 0x11e8, 0x1016, 0x0000},
    {0x40ff, 0x11f0, 0x1054, 0x0000}, {0x00ff, 0x11e8, 0x1056, 0xffff},
};
OamAttr sBomroomPenGateSprite8[4] = {
    {0x80e7, 0x91f0, 0x1097, 0x0000},
    {0x80e7, 0x51e8, 0x1099, 0x0000},
    {0x800f, 0x91f0, 0x1017, 0x0000},
    {0x800f, 0x51e8, 0x1019, 0xffff},
};
OamAttr sBomroomPenGateSprite9[8] = {
    {0x8010, 0x01fb, 0x101a, 0x0000}, {0x0020, 0x01fb, 0x105a, 0x0000},
    {0x0028, 0x01fb, 0x105a, 0x0000}, {0x0030, 0x01fb, 0x101b, 0x0000},
    {0x80e0, 0x01fb, 0x101a, 0x0000}, {0x00f0, 0x01fb, 0x105a, 0x0000},
    {0x00f8, 0x01fb, 0x105a, 0x0000}, {0x0000, 0x01fb, 0x101b, 0xffff},
};
OamAttr *sBomroomPenGateSprites[] = {
    sBomroomPenGateSprite0, sBomroomPenGateSprite1, sBomroomPenGateSprite2, sBomroomPenGateSprite3,
    sBomroomPenGateSprite4, sBomroomPenGateSprite5, sBomroomPenGateSprite6, sBomroomPenGateSprite7,
    sBomroomPenGateSprite8, sBomroomPenGateSprite9,
};
extern const int sBomroomMarkerY[2] = {16, 180};
extern const int sBomroomPenGateX[2] = {0, 256};
extern const int sBomroomHatchPanelY[2] = {8, 184};
extern const int sBomroomHatchPanelX[2] = {128, 128};
extern const int sBomroomPenGateY[2] = {80, 80};
extern const u16 sBomroomSpawnDelays[16] = {
    96, 96, 96, 72, 48, 96, 72, 72, 96, 32, 96, 72, 96, 96, 96, 96,
};
OamAttr sBomroomHatchPanelSprite0[6] = {
    {0x00fb, 0x01f8, 0x101c, 0x0000}, {0x00fb, 0x01f0, 0x101c, 0x0000},
    {0x00fb, 0x01e8, 0x101c, 0x0000}, {0x00fb, 0x0000, 0x101c, 0x0000},
    {0x00fb, 0x0008, 0x101c, 0x0000}, {0x00fb, 0x0010, 0x101c, 0xffff},
};
OamAttr sBomroomHatchPanelSprite1[4] = {
    {0x40f8, 0x01e7, 0x1097, 0x0000},
    {0x00f8, 0x01f7, 0x1099, 0x0000},
    {0x40f8, 0x1009, 0x1097, 0x0000},
    {0x00f8, 0x1001, 0x1099, 0xffff},
};
OamAttr sBomroomHatchPanelSprite2[4] = {
    {0x80f0, 0x01e4, 0x101a, 0x0000},
    {0x80f0, 0x0014, 0x101a, 0x0000},
    {0x40f8, 0x01f0, 0x003c, 0x0000},
    {0x40f8, 0x0000, 0x003d, 0xffff},
};
OamAttr sBomroomHatchPanelSprite3[6] = {
    {0x40f8, 0x0018, 0x1097, 0x0000}, {0x00f8, 0x0028, 0x1099, 0x0000},
    {0x40f8, 0x11d8, 0x1097, 0x0000}, {0x00f8, 0x11d0, 0x1099, 0x0000},
    {0x40f8, 0x01f0, 0x005c, 0x0000}, {0x40f8, 0x0000, 0x005d, 0xffff},
};
OamAttr sBomroomHatchPanelSprite4[6] = {
    {0x00fb, 0x01e0, 0x101c, 0x0000}, {0x00fb, 0x01d8, 0x101c, 0x0000},
    {0x00fb, 0x01d0, 0x101c, 0x0000}, {0x00fb, 0x0018, 0x101c, 0x0000},
    {0x00fb, 0x0020, 0x101c, 0x0000}, {0x00fb, 0x0028, 0x101c, 0xffff},
};
OamAttr *sBomroomHatchPanelSprites[] = {
    sBomroomHatchPanelSprite0, sBomroomHatchPanelSprite1, sBomroomHatchPanelSprite2,
    sBomroomHatchPanelSprite3, sBomroomHatchPanelSprite4,
};
OamAttr sBomroomTopDoorSprite0[8] = {
    {0x00f4, 0x41e8, 0x1014, 0x0000}, {0x80f4, 0x01f8, 0x1016, 0x0000},
    {0x4004, 0x01e8, 0x1054, 0x0000}, {0x0004, 0x01f8, 0x1056, 0x0000},
    {0x00f4, 0x5008, 0x1014, 0x0000}, {0x80f4, 0x1000, 0x1016, 0x0000},
    {0x4004, 0x1008, 0x1054, 0x0000}, {0x0004, 0x1000, 0x1056, 0xffff},
};
OamAttr sBomroomTopDoorSprite1[2] = {
    {0x80f4, 0x81e8, 0x1017, 0x0000},
    {0x80f4, 0x9008, 0x1017, 0xffff},
};
OamAttr sBomroomTopDoorSprite2[4] = {
    {0x80f4, 0x41e5, 0x101f, 0x0000},
    {0x80f4, 0x4013, 0x101f, 0x0000},
    {0x0014, 0x01e5, 0x107a, 0x0000},
    {0x0014, 0x0013, 0x107a, 0xffff},
};
OamAttr sBomroomTopDoorSprite3[4] = {
    {0x80f4, 0x8017, 0x1017, 0x0000},
    {0x80f4, 0x4027, 0x1019, 0x0000},
    {0x80f4, 0x91d9, 0x1017, 0x0000},
    {0x80f4, 0x51d1, 0x1019, 0xffff},
};
OamAttr sBomroomTopDoorSprite4[8] = {
    {0x00f4, 0x4018, 0x1014, 0x0000}, {0x80f4, 0x0028, 0x1016, 0x0000},
    {0x4004, 0x0018, 0x1054, 0x0000}, {0x0004, 0x0028, 0x1056, 0x0000},
    {0x00f4, 0x51d8, 0x1014, 0x0000}, {0x80f4, 0x11d0, 0x1016, 0x0000},
    {0x4004, 0x11d8, 0x1054, 0x0000}, {0x0004, 0x11d0, 0x1056, 0xffff},
};
OamAttr *sBomroomTopDoorSprites[] = {
    sBomroomTopDoorSprite0, sBomroomTopDoorSprite1, sBomroomTopDoorSprite2,
    sBomroomTopDoorSprite3, sBomroomTopDoorSprite4,
};

extern unsigned char *sBomroomBombFrameTimes[];
extern unsigned char sBomroomBombFrameCounts[];
extern void Mg_RenderSpriteBoth(OamAttr *a0, int a1, int a2, int a3, int a4);
extern unsigned char *sBomroomBombSprites[];
extern unsigned char *sBomroomBombLitSprites[];
extern "C" char sBomroomBombsSprite0[];
extern "C" char sBomroomBombsSprite1[];
extern "C" char sBomroomBombsSprite2[];
extern "C" char sBomroomBombsSprite3[];
extern "C" char sBomroomBombsSprite4[];
extern "C" char sBomroomBombsSprite5[];
extern "C" char sBomroomBombsSprite6[];
extern "C" char sBomroomBombsSprite7[];
extern "C" char sBomroomBombsSprite8[];
extern "C" char sBomroomBombsSprite9[];
extern "C" char sBomroomBombsSprite10[];
extern "C" char sBomroomBombsSprite11[];
extern "C" char sBomroomBombsSprite12[];
extern "C" char sBomroomBombsSprite13[];
extern "C" char sBomroomBombsSprite14[];
extern "C" char sBomroomBombsSprite15[];
extern "C" char sBomroomBombsSprite16[];
extern "C" char sBomroomBombsSprite17[];
extern "C" char sBomroomBombsSprite18[];
extern "C" char sBomroomBombsSprite19[];
extern "C" char sBomroomBombsSprite20[];
extern "C" char sBomroomBombsSprite21[];
extern "C" char sBomroomBombsSprite22[];
extern "C" char sBomroomBombsSprite23[];
extern OamAttr *sBomroomBombsSprites[];
extern void RenderOamMainScreen(OamAttr *a0, int a1, int a2, int a3, int a4);
OamAttr sBomroomRoundOverSprite0[21] = {
    {0x00f8, 0x01f8, 0x011d, 0x0000}, {0x00f8, 0x01f0, 0x011d, 0x0000},
    {0x00f8, 0x01e8, 0x011d, 0x0000}, {0x00f8, 0x01e0, 0x011d, 0x0000},
    {0x00f8, 0x01d8, 0x011d, 0x0000}, {0x00f8, 0x01d0, 0x011d, 0x0000},
    {0x00f8, 0x01c8, 0x011d, 0x0000}, {0x00f8, 0x01c0, 0x011d, 0x0000},
    {0x00f8, 0x01b8, 0x011d, 0x0000}, {0x00f8, 0x01b0, 0x011d, 0x0000},
    {0x00f8, 0x0040, 0x011d, 0x0000}, {0x00f8, 0x0038, 0x011d, 0x0000},
    {0x00f8, 0x0030, 0x011d, 0x0000}, {0x00f8, 0x0028, 0x011d, 0x0000},
    {0x00f8, 0x0020, 0x011d, 0x0000}, {0x00f8, 0x0018, 0x011d, 0x0000},
    {0x00f8, 0x0010, 0x011d, 0x0000}, {0x00f8, 0x0008, 0x011d, 0x0000},
    {0x00f8, 0x0000, 0x011d, 0x0000}, {0x00f8, 0x01f8, 0x011d, 0x0000},
    {0x00f8, 0x0048, 0x011d, 0xffff},
};
OamAttr *sBomroomRoundOverSprites = sBomroomRoundOverSprite0;
OamAttr sBomroomMarkerPlainSprite0[8] = {
    {0x00f0, 0x41f0, 0x0110, 0x0000}, {0x4000, 0x01f0, 0x0150, 0x0000},
    {0x80f0, 0x0000, 0x0111, 0x0000}, {0x0000, 0x0000, 0x0151, 0x0000},
    {0x80f0, 0x0008, 0x0112, 0x0000}, {0x0000, 0x0008, 0x0152, 0x0000},
    {0x80f8, 0x0010, 0x0133, 0x0000}, {0x00f0, 0x0010, 0x0154, 0xffff},
};
OamAttr sBomroomMarkerPlainSprite1[8] = {
    {0x00f0, 0x41f0, 0x0114, 0x0000}, {0x80f0, 0x0000, 0x0115, 0x0000},
    {0x80f0, 0x0008, 0x0116, 0x0000}, {0x4000, 0x01f0, 0x0150, 0x0000},
    {0x4000, 0x0000, 0x0151, 0x0000}, {0x0000, 0x0010, 0x0153, 0x0000},
    {0x00f8, 0x0010, 0x0133, 0x0000}, {0x00f0, 0x0010, 0x0154, 0xffff},
};
OamAttr sBomroomMarkerPlainSprite2[7] = {
    {0x00f0, 0x41f0, 0x0117, 0x0000}, {0x00f0, 0x4000, 0x0118, 0x0000},
    {0x4000, 0x01f0, 0x0150, 0x0000}, {0x4000, 0x0000, 0x0151, 0x0000},
    {0x0000, 0x0010, 0x0153, 0x0000}, {0x00f8, 0x0010, 0x0133, 0x0000},
    {0x00f0, 0x0010, 0x0154, 0xffff},
};
OamAttr sBomroomMarkerPlainSprite3[7] = {
    {0x00f0, 0x41f0, 0x011a, 0x0000}, {0x00f0, 0x4000, 0x011b, 0x0000},
    {0x4000, 0x01f0, 0x0150, 0x0000}, {0x4000, 0x0000, 0x0151, 0x0000},
    {0x0000, 0x0010, 0x0153, 0x0000}, {0x00f8, 0x0010, 0x0133, 0x0000},
    {0x00f0, 0x0010, 0x0154, 0xffff},
};
OamAttr *sBomroomMarkerPlainSprites[] = {sBomroomMarkerPlainSprite0, sBomroomMarkerPlainSprite1,
                                         sBomroomMarkerPlainSprite2, sBomroomMarkerPlainSprite3};
OamAttr sBomroomMarkerLitSprite0[3] = {
    {0x40fc, 0x21f0, 0x0134, 0x0000},
    {0x40fc, 0x2000, 0x0135, 0x0000},
    {0x00fc, 0x0010, 0x0113, 0xffff},
};
OamAttr sBomroomMarkerLitSprite1[3] = {
    {0x40fc, 0x21f0, 0x0137, 0x0000},
    {0x40fc, 0x2000, 0x0138, 0x0000},
    {0x00fc, 0x0010, 0x0113, 0xffff},
};
OamAttr sBomroomMarkerLitSprite2[3] = {
    {0x40fc, 0x21f0, 0x013a, 0x0000},
    {0x40fc, 0x2000, 0x013b, 0x0000},
    {0x00fc, 0x0010, 0x0113, 0xffff},
};
OamAttr sBomroomMarkerLitSprite3[3] = {
    {0x40fc, 0x21f0, 0x0130, 0x0000},
    {0x40fc, 0x2000, 0x0131, 0x0000},
    {0x00fc, 0x0010, 0x0113, 0xffff},
};
OamAttr *sBomroomMarkerLitSprites[] = {sBomroomMarkerLitSprite0, sBomroomMarkerLitSprite1,
                                       sBomroomMarkerLitSprite2, sBomroomMarkerLitSprite3};
extern int Mg_GetSubmittedScore(void);
extern void *LoadFile(int handle);
extern void DecompressLZ16(void *src, void *dst);

extern u8 gMainScreenLayers;
extern u8 gSubScreenLayers;
}
extern int ScreenXToPan(int a);
extern int Sound_KeepLoopingWithTrackParams(int a, int b, int c, int d, int e, int f, int g, short h);

/* Runtime asset handles resolved through the overlay 0 file table; the names
   are the ROM's MG/ file names (tools/asset_catalog.py resolve). */
enum dScMgBomroom_c_AssetId {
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

/* A random integer in [0, n): the top 15 bits of the minigames' shared
   generator, scaled (the PACHINKO_RAND of d_s_mg_pachinko.cpp). */
#define BOMROOM_RAND(n) (((((u32)RandomIntInternal(&gMinigameRng.value) >> 16) & 0x7fff) * (n)) >> 15)

/* The state tables' entry types: the round and round-end states take no
   argument, the per-slot and per-bomb states take the slot. */
typedef void (dScMgBomroom_c::*PMF)(int);
typedef void (dScMgBomroom_c::*PMFv)();

/* Stores the scene's level, held to 9998. The ROM stores the new value and
   reloads it for the clamp, the shape of an inline setter on the base
   (d_s_mg_amida.cpp and d_mg3d_esp_anim_set.cpp keep the same clamp, the
   latter even after a store of 0); taking a dScMgBomroom_c * instead adds
   two words. */
static inline void SetSceneLevel(dScMgBase_c *scene, u32 level) {
    scene->mLevel = level;
    if (scene->mLevel > BOMROOM_MAX_LEVEL)
        scene->mLevel = BOMROOM_MAX_LEVEL;
}

#pragma defer_codegen off

/* No member needs explicit destruction: the empty body is the compiler's
 * own vtable store and base-destructor call. The deleting variant reaches
 * dScMgBase_c's operator delete, its immediate base's. */
dScMgBomroom_c::~dScMgBomroom_c()
{
}

/* Draws the round-over sprite once mRoundOver is set. */

void dScMgBomroom_c::DrawRoundOver() {
    if (mRoundOver == 0)
        return;
    RenderOamMainScreen(sBomroomRoundOverSprites, BOMROOM_ROUND_OVER_X, BOMROOM_ROUND_OVER_Y, -1, 1);
}

void dScMgBomroom_c::SetRoundOver() {
    mRoundOver = 1;
}

/* Steps the BG2 y offset mBg2Y (fx32): state 1 raises it by 3 a
 * frame to 0xc0, state 2 waits out the mBg2Hold count, then lowers it by 3
 * a frame back to 0. */

void dScMgBomroom_c::UpdateBg2Lift() {
    u8 state = mBg2State;

    if (state == BG2_LIFT_IDLE) {
        return;
    }

    if (state == BG2_LIFT_RAISE) {
        s32 v;
        s32 shifted;
        mBg2Y += BG2_LIFT_SPEED;
        v = mBg2Y;
        shifted = v >> 0xc;
        if (shifted >= BG2_LIFT_TOP) {
            mBg2Y = (BG2_LIFT_TOP << 12);
            mBg2State = BG2_LIFT_HOLD;
            shifted = BG2_LIFT_TOP;
            mBg2Hold = shifted;
            Sound::PlayBank2_2D(NCS_SE_MGS_ELEVAT1);
            HideExplodedBombs();
        }
        SetBg2Offset(0, shifted);
        return;
    }

    if (state != BG2_LIFT_HOLD) {
        return;
    }

    if (mBg2Hold != 0) {
        mBg2Hold -= 1;
        if (mBg2Hold != 0) {
            return;
        }
        Sound::PlayBank2_2D(NCS_SE_MGS_ELEVAT2);
        return;
    }

    {
        s32 v;
        s32 shifted;
        mBg2Y -= BG2_LIFT_SPEED;
        v = mBg2Y;
        shifted = v >> 0xc;
        if (shifted <= 0) {
            shifted = 0;
            mBg2Y = 0;
            mBg2State = BG2_LIFT_IDLE;
            Sound::PlayBank2_2D(NCS_SE_MGS_ELEVAT1);
        }
        SetBg2Offset(0, shifted);
    }
}

void dScMgBomroom_c::ResetBg2Lift() {
    mBg2Y = 0;
    mBg2State = BG2_LIFT_IDLE;
    mBg2Hold = 0;
    SetBg2Offset(0, 0);
}

/* Draws the two mMarkers sprite records that are active. */

void dScMgBomroom_c::Marker_DrawAll() {
    int i;
    for (i = 0; i < BOMROOM_NUM_MARKERS; i++) {
        if (mMarkers[i].gate != 0) {
            int xv = mMarkers[i].x;
            int yv = mMarkers[i].y;
            int idx = mMarkers[i].idx;
            int sx = xv >> 12;
            int sy = yv >> 12;
            Hud_RenderSprite((i != 0) ? sBomroomMarkerLitSprites[idx]
                                      : sBomroomMarkerPlainSprites[idx],
                             sx, sy, -1, 1);
        }
    }
}

void dScMgBomroom_c::Marker_UpdateAll() {
    int i;
    for (i = 0; i < BOMROOM_NUM_MARKERS; i++) {
        if (mMarkers[i].state) {
            mMarkers[i].timer = mMarkers[i].timer + 1;
            if (mMarkers[i].timer >= MARKER_TICKS) {
                mMarkers[i].timer = 0;
                mMarkers[i].idx = mMarkers[i].idx + 1;
                mMarkers[i].idx = mMarkers[i].idx & MARKER_FRAME_MASK;
            }
        }
    }
}

void dScMgBomroom_c::Marker_Show(int idx) {
    mMarkers[idx].state = 1;
    mMarkers[idx].gate = 1;
    mMarkers[idx].x = FX32_CONST(128);
    mMarkers[idx].y = sBomroomMarkerY[idx] << 12;
    mMarkers[idx].timer = 0;
    mMarkers[idx].idx = 0;
}

/* The scene keeps its per-slot UI state in the two-entry Slot arrays
 * mHatchPanels, mPenGates and mMarkers. */

void dScMgBomroom_c::Marker_HideAll() {
    int slot;
    for (slot = 0; slot < BOMROOM_NUM_MARKERS; slot++) {
        mMarkers[slot].state = 0;
        mMarkers[slot].gate = 0;
    }
}

void Bomroom_DrawScore(void)
{
    Mg_DrawTopRightCounter(Mg_GetSubmittedScore(), 4 /* digits */);
}

void dScMgBomroom_c::TopDoor_Close() {
    mTopDoor[0].state = TOP_DOOR_CLOSING;
    Sound::PlayBank2_2D(NCS_SE_MGS_DOORCLS);
}

void dScMgBomroom_c::TopDoor_Open() {
    mTopDoor[0].state = TOP_DOOR_OPENING;
    Sound::PlayBank2_2D(NCS_SE_MGS_DOOROPN);
}

void dScMgBomroom_c::TopDoor_Draw() {
    if (mTopDoor[0].level == 0)
        return;
    RenderOamMainScreen(sBomroomTopDoorSprites[mTopDoor[0].idx], mTopDoor[0].x >> 0xc,
                        mTopDoor[0].y >> 0xc, -1, 2); /* OAM priority 2 */
}

// The top door is a one-record array: its state handlers take the index the
// shared PMF signature passes (TopDoor_Update always passes 0), the same way
// the two-slot mPenGates handlers index theirs.

void dScMgBomroom_c::TopDoor_StateClosing(int index) {
    if (mTopDoor[index].idx != 0) {
        mTopDoor[index].timer++;
        if (mTopDoor[index].timer < TOP_DOOR_TICKS)
            return;
        mTopDoor[index].timer = 0;
        mTopDoor[index].idx--;
    } else {
        mTopDoor[index].state = TOP_DOOR_SHUT;
    }
}

void dScMgBomroom_c::TopDoor_StateOpen(int index) {}

void dScMgBomroom_c::TopDoor_StateOpening(int index) {
    if (mTopDoor[index].idx >= TOP_DOOR_LAST_FRAME) {
        mTopDoor[index].idx = TOP_DOOR_LAST_FRAME;
        mTopDoor[index].state = TOP_DOOR_OPEN;
        return;
    }
    mTopDoor[index].timer++;
    if (mTopDoor[index].timer < TOP_DOOR_TICKS) {
        return;
    }
    mTopDoor[index].timer = 0;
    mTopDoor[index].idx++;
    if (mTopDoor[index].idx >= TOP_DOOR_LAST_FRAME) {
        mTopDoor[index].idx = TOP_DOOR_LAST_FRAME;
        mTopDoor[index].state = TOP_DOOR_OPEN;
    }
}

void dScMgBomroom_c::TopDoor_StateShut(int index) {
    mTopDoor[index].timer = 0;
}

extern "C" PMF sBomroomTopDoorStateTable[];
void dScMgBomroom_c::TopDoor_Update() {
    if (!mTopDoor[0].gate)
        return;
    (this->*sBomroomTopDoorStateTable[mTopDoor[0].state])(0);
}

void dScMgBomroom_c::TopDoor_Show() {
    mTopDoor[0].gate = 1;
    mTopDoor[0].state = TOP_DOOR_SHUT;
    mTopDoor[0].idx = 0;
    mTopDoor[0].level = 1;
    mTopDoor[0].timer = 0;
    mTopDoor[0].x = FX32_CONST(128);
    mTopDoor[0].y = FX32_CONST(8);
}

void dScMgBomroom_c::TopDoor_Hide() {
    mTopDoor[0].gate = 0;
    mTopDoor[0].level = 0;
}

void dScMgBomroom_c::PenGate_DrawAll() {
    int i;
    for (i = 0; i < BOMROOM_NUM_PEN_GATES; i++) {
        int xv = mPenGates[i].x >> 12;
        int yv = mPenGates[i].y >> 12;
        int k = mPenGates[i].level;
        if (i != 0) k += PEN_GATE_SPRITES_PER_COLOR;
        Hud_RenderSprite(sBomroomPenGateSprites[k], xv, yv, -1, -1);
    }
}

void dScMgBomroom_c::PenGate_StateClosing(int index) {
    if (mPenGates[index].level != 0) {
        mPenGates[index].timer++;
        if (mPenGates[index].timer < PEN_GATE_CLOSE_TICKS)
            return;
        mPenGates[index].timer = 0;
        mPenGates[index].level--;
    } else {
        mPenGates[index].state = PEN_GATE_SHUT;
    }
}

void dScMgBomroom_c::PenGate_StateHold(int index) {
    if (mPenGates[index].timer != 0) {
        mPenGates[index].timer--;
        if ((s16)mPenGates[index].timer < 0)
            mPenGates[index].timer = 0;
        return;
    }

    mPenGates[index].state = PEN_GATE_CLOSING;
}

void dScMgBomroom_c::PenGate_StateOpening(int index) {
    mPenGates[index].timer++;
    if (mPenGates[index].timer < PEN_GATE_OPEN_TICKS)
        return;
    mPenGates[index].timer = 0;
    mPenGates[index].level++;
    if (mPenGates[index].level >= PEN_GATE_LAST_LEVEL) {
        mPenGates[index].state = PEN_GATE_HOLD;
        mPenGates[index].timer = PEN_GATE_HOLD_FRAMES;
    }
}

void dScMgBomroom_c::PenGate_StateShut(int index) {
    mPenGates[index].timer = 0;
}

extern "C" PMF sBomroomPenGateStateTable[];
void dScMgBomroom_c::PenGate_UpdateAll() {
    for (int slot = 0; slot < BOMROOM_NUM_PEN_GATES; slot++) {
        if (mPenGates[slot].gate) {
            u8 state = mPenGates[slot].state;
            (this->*sBomroomPenGateStateTable[state])(slot);
        }
    }
}

void dScMgBomroom_c::PenGate_ShowAll() {
    int i;
    for (i = 0; i < BOMROOM_NUM_PEN_GATES; i++) {
        mPenGates[i].gate = 1;
        mPenGates[i].state = PEN_GATE_SHUT;
        mPenGates[i].idx = 1;
        mPenGates[i].x = sBomroomPenGateX[i] << 0xc;
        mPenGates[i].y = sBomroomPenGateY[i] << 0xc;
        mPenGates[i].level = 0;
        mPenGates[i].timer = 0;
    }
}

void dScMgBomroom_c::PenGate_Open(int index) {
    unsigned char st = mPenGates[index].state;
    if (st != 0) {
        if (st == PEN_GATE_HOLD) {
            mPenGates[index].timer = PEN_GATE_HOLD_FRAMES;
        } else {
            mPenGates[index].state = PEN_GATE_OPENING;
        }
        return;
    }
    mPenGates[index].state = PEN_GATE_OPENING;
    SetBg0Offset(BG0_GATE_OPEN_X, 0);
}

void dScMgBomroom_c::PenGate_HideAll() {
    int slot;
    for (slot = 0; slot < BOMROOM_NUM_PEN_GATES; slot++) {
        mPenGates[slot].gate = 0;
        mPenGates[slot].idx = 0;
    }
}

void dScMgBomroom_c::HatchPanel_DrawAll() {
    int i;
    for (i = 0; i < BOMROOM_NUM_HATCH_PANELS; i++) {
        if (mHatchPanels[i].idx != 0) {
            int xv = mHatchPanels[i].x >> 12;
            int yv = mHatchPanels[i].y >> 12;
            int k = mHatchPanels[i].level;
            OamAttr *v = (i == 0) ? sBomroomTopDoorSprites[k] : sBomroomHatchPanelSprites[k];
            Hud_RenderSprite(v, xv, yv, -1, 1);
        }
    }
}

void dScMgBomroom_c::HatchPanel_StateRevert(int index) {
    if (mHatchPanels[index].level != 0) {
        mHatchPanels[index].timer++;
        if (mHatchPanels[index].timer < HATCH_REVERT_TICKS)
            return;
        mHatchPanels[index].timer = 0;
        mHatchPanels[index].level--;
    } else {
        mHatchPanels[index].state = HATCH_IDLE;
    }
}

void dScMgBomroom_c::HatchPanel_StateHeld(int index) {}

void dScMgBomroom_c::HatchPanel_StateAnimate(int index) {
    mHatchPanels[index].timer += 1;
    if (mHatchPanels[index].timer < HATCH_ANIMATE_TICKS)
        return;
    mHatchPanels[index].timer = 0;
    mHatchPanels[index].level += 1;
    if (index == 0) {
        u8 level = mHatchPanels[index].level;
        if (level == HATCH_NUDGE_LEVEL_1 || level == HATCH_NUDGE_LEVEL_2) {
            mMarkers[0].y += FX32_CONST(8);
        }
    }
    if (mHatchPanels[index].level == HATCH_MARKER_SHOW_LEVEL && index == 1)
        Marker_Show(index);
    if (mHatchPanels[index].level >= HATCH_LAST_LEVEL)
        mHatchPanels[index].state = HATCH_HELD;
}

void dScMgBomroom_c::HatchPanel_StateIdle(int index) {
    mHatchPanels[index].timer = 0;
}

extern "C" PMF sBomroomHatchPanelStateTable[];
void dScMgBomroom_c::HatchPanel_UpdateAll() {
    for (int slot = 0; slot < BOMROOM_NUM_HATCH_PANELS; slot++) {
        if (mHatchPanels[slot].gate) {
            u8 state = mHatchPanels[slot].state;
            (this->*sBomroomHatchPanelStateTable[state])(slot);
        }
    }
}

void dScMgBomroom_c::HatchPanel_ShowAll() {
    int i;
    for (i = 0; i < BOMROOM_NUM_HATCH_PANELS; i++) {
        mHatchPanels[i].gate = 1;
        mHatchPanels[i].state = HATCH_IDLE;
        mHatchPanels[i].x = sBomroomHatchPanelX[i] << 0xc;
        mHatchPanels[i].y = sBomroomHatchPanelY[i] << 0xc;
        mHatchPanels[i].level = 0;
        mHatchPanels[i].timer = 0;
        mHatchPanels[i].idx = 1;
    }
}

void dScMgBomroom_c::HatchPanel_HideAll() {
    int slot;
    for (slot = 0; slot < BOMROOM_NUM_HATCH_PANELS; slot++) {
        mHatchPanels[slot].gate = 0;
        mHatchPanels[slot].idx = 0;
    }
}

void dScMgBomroom_c::HatchPanel_Activate(int index) {
    if (mHatchPanels[index].state != HATCH_IDLE)
        return;
    mHatchPanels[index].state = HATCH_ANIMATE;
    Sound::PlayBank2_2D(NCS_SE_MGS_DOOROPN);
    if (index != 0) return;
    Marker_Show(index);
}

void dScMgBomroom_c::DrawRemaining() {
    if (mShowTally == 0)
        return;
    Mg_DrawBigNumber(BOMROOM_TALLY_X, BOMROOM_TALLY_Y, mTallyCount, 1, -1, 0, 0);
}

void dScMgBomroom_c::CountSortedBombs() {
    int plain, colored, i;
    colored = 0;
    plain = 0;
    for (i = 0; i < BOMROOM_NUM_BOMBS; i++) {
        if (mBombs[i].active == 0) continue;
        if (mBombs[i].state != BOMB_IN_PEN) continue;
        if (mBombs[i].color != 0) colored++;
        else plain++;
    }
    if (plain >= BOMROOM_SORT_TARGET) {
        mSceneState = ROUND_END;
        mSubState = 0;
        mBlastPen = 0;
        mWinColor = 0;
        SetSceneLevel(this, mLevel + 1);
        mFusesFrozen = 1;
        Sound::PlayBank2_2D(NCS_SE_MGS_BWHIST);
    } else if (colored >= BOMROOM_SORT_TARGET) {
        mSceneState = ROUND_END;
        mSubState = 0;
        mBlastPen = 0;
        mWinColor = 1;
        SetSceneLevel(this, mLevel + 1);
        mFusesFrozen = 1;
        Sound::PlayBank2_2D(NCS_SE_MGS_BWHIST);
    }
}

/* Bomb `picked` has gone off. Its pen byte is 0 when it
 * was loose: every other live bomb not yet sorted (state 5) is knocked into
 * state 3 for 0x20 frames. Otherwise only the bombs of that pen's color and
 * the idle ones are. The first blast also records its pen in mBlastPen and
 * sets mSceneState to 3. */
void dScMgBomroom_c::OnBombExploded(int picked) {
    int i;
    for (i = 0; i < BOMROOM_NUM_BOMBS; i++) {
        if (mBombs[i].active == 0 || i == picked)
            continue;
        if (mBombs[picked].pen == 0) {
            if (mBombs[i].state != BOMB_IN_PEN) {
                mBombs[i].state = BOMB_CHAIN_DELAY;
                mBombs[i].marchDelay = BOMB_CHAIN_DELAY_FRAMES;
            }
        } else {
            if (mBombs[i].state == BOMB_IN_PEN && mBombs[i].color + 1 == mBombs[picked].pen) {
                mBombs[i].state = BOMB_CHAIN_DELAY;
                mBombs[i].marchDelay = BOMB_CHAIN_DELAY_FRAMES;
            }
            if (mBombs[i].state <= BOMB_WALK) {
                mBombs[i].state = BOMB_CHAIN_DELAY;
                mBombs[i].marchDelay = BOMB_CHAIN_DELAY_FRAMES;
            }
        }
    }
    if (mBlastPen != 0)
        return;
    mBlastPen = mBombs[picked].pen + 1;
    mStateTimer = BOMROOM_BLAST_DELAY;
    mSceneState = ROUND_END;
    mSubState = 0;
}

/* Steps one bomb's animation: the frame advances when its counter
 * reaches the per-type frame time, playing its sound effects, and
 * wraps (or holds, for type 3) at the per-type frame count. */

void dScMgBomroom_c::Bomb_Animate(int index) {
    int type;
    int frame;
    int max;

    mBombs[index].counter += 1;
    type = mBombs[index].type;
    frame = mBombs[index].frame;

    if (type != BOMB_TYPE_EXPLOSION && type != 0 && mSceneState != ROUND_END) {
        mBombs[index].sound = Sound_KeepLoopingWithTrackParams(mBombs[index].sound, NCS_SEQARC_SYSTEM, NCS_SE_MGS_BSMOKE, BOMROOM_BOMB_SOUND_TRACK, 0, 0,
                               ScreenXToPan(mBombs[index].x), 0);
    }

    if (mBombs[index].counter >= sBomroomBombFrameTimes[type][frame]) {
        frame++;
        mBombs[index].frame = frame;
        mBombs[index].counter = 0;
        if (type != BOMB_TYPE_EXPLOSION && mBombs[index].state != BOMB_HELD && (type != 0 || mBombs[index].state != BOMB_IN_PEN)) {
            if (mBombs[index].active == 1 && mSceneState != ROUND_END) {
                if (mBombs[index].color != 0) {
                    PlayBank2AtScreenX(NCS_SE_MGS_BSTEP_B, mBombs[index].x);
                } else {
                    PlayBank2AtScreenX(NCS_SE_MGS_BSTPE_R, mBombs[index].x);
                }
            }
        }
        if (type == BOMB_TYPE_EXPLOSION && frame == 1) {
            PlayBank2AtScreenX(NCS_SE_MGS_BOMBOM, mBombs[index].x);
        }
    }

    max = sBomroomBombFrameCounts[type];
    if (frame < max) {
        return;
    }
    if (type == BOMB_TYPE_EXPLOSION) {
        mBombs[index].active = 0;
        mBombs[index].visible = 0;
    } else {
        max = 0;
    }
    mBombs[index].frame = max;
}

void dScMgBomroom_c::Bomb_CheckSorted(int index) {
    u8 color = mBombs[index].color;
    int x = mBombs[index].x >> 0xc;
    int y = mBombs[index].y >> 0xc;
    if (color != 0) {
        if (x <= BOMROOM_RIGHT_PEN_X) return;
        if (y <= BOMROOM_PEN_TOP_Y) return;
        if (y >= BOMROOM_PEN_BOTTOM_Y) return;
        mBombs[index].state = BOMB_IN_PEN;
        mBombs[index].type = 0;
        mBombs[index].frame = 0;
        mBombs[index].counter = 0;
        mBombs[index].speed = BOMB_WALK_SPEED;
        PlayBank2AtScreenX(NCS_SE_MGS_BSMKDWN, mBombs[index].x);
    } else {
        if (x >= BOMROOM_LEFT_PEN_X) return;
        if (y <= BOMROOM_PEN_TOP_Y) return;
        if (y >= BOMROOM_PEN_BOTTOM_Y) return;
        mBombs[index].state = BOMB_IN_PEN;
        mBombs[index].type = 0;
        mBombs[index].frame = 0;
        mBombs[index].counter = 0;
        mBombs[index].speed = BOMB_WALK_SPEED;
        PlayBank2AtScreenX(NCS_SE_MGS_BSMKDWN, mBombs[index].x);
    }
}

void dScMgBomroom_c::Bomb_CheckWrongPen(int index) {
    unsigned char color = mBombs[index].color;
    int x = mBombs[index].x >> 12;
    int y = mBombs[index].y >> 12;

    if (color != 0) {
        if (x >= BOMROOM_LEFT_PEN_X)
            return;
        if (y <= BOMROOM_PEN_TOP_Y)
            return;
        if (y >= BOMROOM_PEN_BOTTOM_Y)
            return;
        mBombs[index].fuse = 0;
        mBombs[index].state = BOMB_EXPLODING;
        mBombs[index].type = BOMB_TYPE_EXPLOSION;
        mBombs[index].frame = 0;
        mBombs[index].counter = 0;
        mBombs[index].pen = 1;
        mBombs[index].exploded = 1;
        OnBombExploded(index);
    } else {
        if (x <= BOMROOM_RIGHT_PEN_X)
            return;
        if (y <= BOMROOM_PEN_TOP_Y)
            return;
        if (y >= BOMROOM_PEN_BOTTOM_Y)
            return;
        mBombs[index].fuse = 0;
        mBombs[index].state = BOMB_EXPLODING;
        mBombs[index].type = BOMB_TYPE_EXPLOSION;
        mBombs[index].frame = 0;
        mBombs[index].counter = 0;
        mBombs[index].pen = BOMB_PEN_RIGHT;
        mBombs[index].exploded = 1;
        OnBombExploded(index);
    }
}

/* Picks up a bomb under the stylus: a touch within 12 units across and 15
 * down of it, while nothing is held (mHeldColor is 0xff). grabX/grabY keep the
 * stylus-minus-bomb offset. */

void dScMgBomroom_c::Bomb_CheckGrab(int index) {
    u8 slot = gActivePlayerSlot;
    int touchBegan = 0;
    int dx, dy;
    if (gTouchInfo[slot].held != 0)
        touchBegan = gTouchInfo[slot].edge != 0;
    if (touchBegan == 0)
        return;
    if (mHeldColor != BOMB_NONE_HELD) return;
    dx = gTouchInfo[slot].x - (mBombs[index].x >> 0xc);
    dy = gTouchInfo[slot].y - (mBombs[index].y >> 0xc);
    if (dx > BOMB_GRAB_HALF_WIDTH) return;
    if (dx < -BOMB_GRAB_HALF_WIDTH) return;
    if (dy > BOMB_GRAB_HALF_HEIGHT) return;
    if (dy < -BOMB_GRAB_HALF_HEIGHT) return;
    mHeldColor = mBombs[index].color;
    mBombs[index].type = 1;
    mBombs[index].state = BOMB_HELD;
    mBombs[index].grabX = dx << 0xc;
    mBombs[index].grabY = dy << 0xc;
    mBombs[index].overPen = 0;
    PlayBank2AtScreenX(NCS_SE_MGS_TUKAMU, mBombs[index].x);
}

void dScMgBomroom_c::Bomb_PushApart(int index) {
    int x, y, py, dx, dy1, ang, a, dy2, sy, px;

    x = mBombs[index].x >> 12;
    y = mBombs[index].y >> 12;

    if (x + BOMB_RADIUS > BOMROOM_FIELD_W) {
        mBombs[index].angle = DEG(180) - mBombs[index].angle;
        mBombs[index].x = FX32_CONST(244);
    } else if (x - BOMB_RADIUS < 0) {
        mBombs[index].angle = DEG(180) - mBombs[index].angle;
        mBombs[index].x = FX32_CONST(12);
    }

    if (y + BOMB_RADIUS > BOMROOM_FIELD_H) {
        mBombs[index].angle = 0 - mBombs[index].angle;
        mBombs[index].y = FX32_CONST(172);
    } else if (y - BOMB_RADIUS < 0) {
        mBombs[index].angle = 0 - mBombs[index].angle;
        mBombs[index].y = FX32_CONST(12);
    }

    px = mBombs[index].x >> 12;
    py = mBombs[index].y >> 12;

    if (px + BOMB_RADIUS > BOMROOM_RIGHT_PEN_X && py + BOMB_RADIUS > BOMROOM_PEN_TOP_Y && py - BOMB_RADIUS < BOMROOM_PEN_BOTTOM_Y) {
        dx = px - BOMROOM_RIGHT_PEN_X;
        dy1 = py - BOMROOM_PEN_TOP_Y;
        dy2 = BOMROOM_PEN_BOTTOM_Y - py;
        if (px <= BOMROOM_RIGHT_PEN_X && py >= BOMROOM_PEN_TOP_Y && py <= BOMROOM_PEN_BOTTOM_Y) {
            mBombs[index].angle = DEG(180) - mBombs[index].angle;
            mBombs[index].x = FX32_CONST(180);
        } else if (px > BOMROOM_RIGHT_PEN_X && py < BOMROOM_PEN_TOP_Y) {
            mBombs[index].angle = 0 - mBombs[index].angle;
            mBombs[index].y = FX32_CONST(52);
        } else if (px > BOMROOM_RIGHT_PEN_X && py > BOMROOM_PEN_BOTTOM_Y) {
            mBombs[index].angle = 0 - mBombs[index].angle;
            mBombs[index].y = FX32_CONST(140);
        } else if (px > BOMROOM_RIGHT_PEN_X && py > BOMROOM_PEN_TOP_Y && py < BOMROOM_PEN_BOTTOM_Y) {
            if (dy1 < dy2) {
                if (dx < dy1) {
                    mBombs[index].angle = DEG(180) - mBombs[index].angle;
                    mBombs[index].x = FX32_CONST(180);
                } else {
                    mBombs[index].angle = 0 - mBombs[index].angle;
                    mBombs[index].y = FX32_CONST(52);
                }
            } else {
                if (dx < dy2) {
                    mBombs[index].angle = DEG(180) - mBombs[index].angle;
                    mBombs[index].x = FX32_CONST(180);
                } else {
                    mBombs[index].angle = 0 - mBombs[index].angle;
                    mBombs[index].y = FX32_CONST(140);
                }
            }
        } else {
            if (py >= BOMROOM_PEN_MID_Y) {
                sy = BOMROOM_RIGHT_PEN_X - px;
            } else {
                dy2 = BOMROOM_PEN_TOP_Y - py;
                sy = BOMROOM_RIGHT_PEN_X - px;
            }
            cstd::sqrt((sy * sy + dy2 * dy2));
            ang = (u16)cstd::atan2(dy2, sy);
            mBombs[index].x = (FX32_CONST(0.046875) - FX_MUL(FX_CosIdx(ang >> 4), BOMB_CORNER_PUSH_SCALE)) << 12;
            if (py >= BOMROOM_PEN_MID_Y) {
                mBombs[index].y = (FX32_CONST(0.03125) - FX_MUL(FX_SinIdx(ang >> 4), BOMB_CORNER_PUSH_SCALE)) << 12;
            } else {
                mBombs[index].y = (FX32_CONST(0.015625) - FX_MUL(FX_SinIdx(ang >> 4), BOMB_CORNER_PUSH_SCALE)) << 12;
            }
            a = mBombs[index].angle;
            if (FX_CosIdx(a >> 4) > 0) {
                mBombs[index].angle = DEG(180) - a;
            } else {
                mBombs[index].angle = 0 - a;
            }
        }
    }

    if (px - BOMB_RADIUS >= BOMROOM_LEFT_PEN_X) return;
    if (py + BOMB_RADIUS <= BOMROOM_PEN_TOP_Y) return;
    if (py - BOMB_RADIUS >= BOMROOM_PEN_BOTTOM_Y) return;

    dy2 = BOMROOM_LEFT_PEN_X - px;
    dy1 = py - BOMROOM_PEN_TOP_Y;
    sy = BOMROOM_PEN_BOTTOM_Y - py;
    if (px >= BOMROOM_LEFT_PEN_X && py >= BOMROOM_PEN_TOP_Y && py <= BOMROOM_PEN_BOTTOM_Y) {
        mBombs[index].angle = DEG(180) - mBombs[index].angle;
        mBombs[index].x = FX32_CONST(76);
        return;
    }
    if (px < BOMROOM_LEFT_PEN_X && py < BOMROOM_PEN_TOP_Y) {
        mBombs[index].angle = 0 - mBombs[index].angle;
        mBombs[index].y = FX32_CONST(52);
        return;
    }
    if (px < BOMROOM_LEFT_PEN_X && py > BOMROOM_PEN_BOTTOM_Y) {
        mBombs[index].angle = 0 - mBombs[index].angle;
        mBombs[index].y = FX32_CONST(140);
        return;
    }
    if (px < BOMROOM_LEFT_PEN_X && py > BOMROOM_PEN_TOP_Y && py < BOMROOM_PEN_BOTTOM_Y) {
        if (dy1 < sy) {
            if (dy2 < dy1) {
                mBombs[index].angle = DEG(180) - mBombs[index].angle;
                mBombs[index].x = FX32_CONST(76);
                return;
            }
            mBombs[index].angle = 0 - mBombs[index].angle;
            mBombs[index].y = FX32_CONST(52);
            return;
        }
        if (dy2 < sy) {
            mBombs[index].angle = DEG(180) - mBombs[index].angle;
            mBombs[index].x = FX32_CONST(76);
            return;
        }
        mBombs[index].angle = 0 - mBombs[index].angle;
        mBombs[index].y = FX32_CONST(140);
        return;
    }

    if (py < BOMROOM_PEN_MID_Y) {
        sy = BOMROOM_PEN_TOP_Y - py;
    }
    cstd::sqrt((dy2 * dy2 + sy * sy));
    ang = (u16)cstd::atan2(sy, dy2);
    mBombs[index].x = (FX32_CONST(0.015625) - FX_MUL(FX_CosIdx(ang >> 4), BOMB_CORNER_PUSH_SCALE)) << 12;
    if (py >= BOMROOM_PEN_MID_Y) {
        mBombs[index].y = (FX32_CONST(0.03125) - FX_MUL(FX_SinIdx(ang >> 4), BOMB_CORNER_PUSH_SCALE)) << 12;
    } else {
        mBombs[index].y = (FX32_CONST(0.015625) - FX_MUL(FX_SinIdx(ang >> 4), BOMB_CORNER_PUSH_SCALE)) << 12;
    }
    a = mBombs[index].angle;
    if (FX_CosIdx(a >> 4) < 0) {
        mBombs[index].angle = DEG(180) - a;
    } else {
        mBombs[index].angle = 0 - a;
    }
}

void dScMgBomroom_c::DrawBombs() {
    int i;
    for (i = 0; i < BOMROOM_NUM_BOMBS; i++) {
        if (mBombs[i].visible == 0)
            continue;
        {
            int type = mBombs[i].type;
            int palette = 1;
            int frame, color;
            unsigned char sprite;
            int state;
            int fy;
            int x, y;
            if (type == BOMB_TYPE_EXPLOSION)
                palette = 0;
            color = mBombs[i].color;
            frame = mBombs[i].frame;
            if (color != 0) {
                sprite = sBomroomBombLitSprites[type][frame];
            } else {
                sprite = sBomroomBombSprites[type][frame];
            }
            state = mBombs[i].state;
            x = mBombs[i].x >> 12;
            fy = mBombs[i].y;
            y = fy >> 12;
            if (state == BOMB_MARCH) {
                if (mBombs[i].substate == BOMB_MARCH_LINED_UP) {
                    y = (fy - mBg2Y) >> 12;
                }
            }
            Mg_RenderSpriteBoth(sBomroomBombsSprites[sprite], x, y, -1, palette);
        }
    }
}

void dScMgBomroom_c::CheckColorComplete() {
    int nColored = 0;
    int nPlain = 0;
    int nLined = 0;
    int i;

    for (i = 0; i < BOMROOM_NUM_BOMBS; i++) {
        if (mBombs[i].active != 0) {
            if (mBlastPen == 1) {
                if (mBombs[i].color != 0) {
                    int col;
                    int row;
                    mBombs[i].substate = BOMB_MARCH_TO_LINE;
                    col = nColored;
                    row = 0;
                    mBombs[i].marchDelay = (unsigned short)(nLined * 8);
                    while (col >= LINE_COLS_PER_COLOR) {
                        col -= LINE_COLS_PER_COLOR;
                        row++;
                    }
                    mBombs[i].lineSlot = (unsigned char)(row * LINE_SLOTS_PER_ROW + col);
                    nColored++;
                    nLined++;
                } else {
                    int col;
                    int row;
                    /* The ROM keeps this store, overwritten below. */
                    mBombs[i].lineSlot = (unsigned char)nPlain;
                    mBombs[i].substate = BOMB_MARCH_TO_LINE;
                    col = nPlain;
                    mBombs[i].marchDelay = (unsigned short)(nLined * 8);
                    row = 0;
                    while (col >= LINE_COLS_PER_COLOR) {
                        col -= LINE_COLS_PER_COLOR;
                        row++;
                    }
                    mBombs[i].lineSlot = (unsigned char)(row * LINE_SLOTS_PER_ROW + col + LINE_COLS_PER_COLOR);
                    nPlain++;
                    nLined++;
                }
            } else if (mBlastPen != 0) {
                mBombs[i].lineSlot = (unsigned char)nLined;
                mBombs[i].substate = BOMB_MARCH_TO_LINE;
                mBombs[i].marchDelay = (unsigned short)(nLined * 8);
                nLined++;
            } else {
                if (mWinColor == mBombs[i].color && mBombs[i].state == BOMB_MARCH) {
                    mBombs[i].lineSlot = (unsigned char)nLined;
                    mBombs[i].substate = BOMB_MARCH_TO_LINE;
                    mBombs[i].marchDelay = (unsigned short)(nLined * 8);
                    nLined++;
                }
            }
        }
    }
    TopDoor_Open();
}

void dScMgBomroom_c::BombMarch_LinedUp(int index) {}

void dScMgBomroom_c::BombMarch_ToLine(int index) {
    if (mBombs[index].marchDelay != 0) {
        mBombs[index].marchDelay -= 1;
        if ((s16)mBombs[index].marchDelay < 0)
            mBombs[index].marchDelay = 0;
        return;
    }
    {
        int slot = mBombs[index].lineSlot;
        int row = 0;
        int curX, curY, targetY, targetX;
        while (slot >= LINE_SLOTS_PER_ROW) { slot -= LINE_SLOTS_PER_ROW; row++; }
        targetX = slot * LINE_SLOT_WIDTH + LINE_X0;
        targetY = row * LINE_ROW_HEIGHT - LINE_Y0;
        curX = mBombs[index].x >> 12;
        curY = mBombs[index].y >> 12;
        if (targetX == curX && targetY == curY) {
            mBombs[index].substate = BOMB_MARCH_LINED_UP;
            if (mBombs[index].color != 0)
                PlayBank2AtScreenX(NCS_SE_MGS_BSTEP_B, mBombs[index].x);
            else
                PlayBank2AtScreenX(NCS_SE_MGS_BSTPE_R, mBombs[index].x);
            return;
        }
        if (targetY != curY) {
            mBombs[index].y += mBombs[index].speed;
            if ((mBombs[index].y >> 12) >= targetY)
                mBombs[index].y = targetY << 12;
            return;
        }
        if (targetX > curX) {
            mBombs[index].x += mBombs[index].speed;
            if (targetX <= (mBombs[index].x >> 12))
                mBombs[index].x = targetX << 12;
        } else if (targetX < curX) {
            mBombs[index].x -= mBombs[index].speed;
            if (targetX >= curX)
                mBombs[index].x = targetX << 12;
        }
    }
}

void dScMgBomroom_c::BombMarch_Offscreen(int index) {}

void dScMgBomroom_c::BombMarch_Exit(int index) {
    int color, x;
    {
        fx16 cos = FX_CosIdx(mBombs[index].angle >> 4);
        mBombs[index].x += FX_MUL(cos, mBombs[index].speed);
    }
    {
        fx16 sin = FX_SinIdx(mBombs[index].angle >> 4);
        mBombs[index].y += FX_MUL(sin, mBombs[index].speed);
    }
    color = mBombs[index].color;
    x = mBombs[index].x >> 12;
    if (color != 0) {
        if (x >= BOMB_EXIT_RIGHT_X) {
            mBombs[index].substate = BOMB_MARCH_OFFSCREEN;
            mBombs[index].x = FX32_CONST(128);
            mBombs[index].y = -FX32_CONST(240);
        }
    } else {
        if (x <= -BOMB_EXIT_LEFT_X) {
            mBombs[index].substate = BOMB_MARCH_OFFSCREEN;
            mBombs[index].x = FX32_CONST(128);
            mBombs[index].y = -FX32_CONST(240);
        }
    }
    PenGate_Open(mBombs[index].color);
}

void dScMgBomroom_c::BombMarch_ToGate(int index) {
    int color, x, z, tx, ty;

    tx = (mBombs[index].color != 0) ? BOMROOM_FIELD_W : 0;
    ty = BOMROOM_PEN_MID_Y;
    tx -= mBombs[index].x >> 12;
    ty -= mBombs[index].y >> 12;

    mBombs[index].angle = cstd::atan2(ty, tx);

    {
        fx16 cos = FX_CosIdx(mBombs[index].angle >> 4);
        mBombs[index].x += FX_MUL(cos, mBombs[index].speed);
    }
    {
        fx16 sin = FX_SinIdx(mBombs[index].angle >> 4);
        mBombs[index].y += FX_MUL(sin, mBombs[index].speed);
    }

    color = mBombs[index].color;
    x = mBombs[index].x >> 12;
    z = mBombs[index].y >> 12;
    tx = color ? BOMROOM_FIELD_W : 0;

    if (x <= tx + BOMB_GATE_TOLERANCE && x >= tx - BOMB_GATE_TOLERANCE && z <= BOMROOM_PEN_MID_Y + BOMB_GATE_TOLERANCE && z >= BOMROOM_PEN_MID_Y - BOMB_GATE_TOLERANCE) {
        mBombs[index].substate = 1;
        if (mBombs[index].color != 0)
            mBombs[index].angle = 0;
        else
            mBombs[index].angle = DEG(180);
    }

    PenGate_Open(mBombs[index].color);
}

/* Runs the bomb's current handler: its substate indexes the
 * pointer-to-member table sBomroomBombMarchTable. */

extern "C" PMF sBomroomBombMarchTable[];
void dScMgBomroom_c::Bomb_StateMarch(int index) {
    unsigned char state = mBombs[index].substate;
    (this->*sBomroomBombMarchTable[state])(index);
}

/* Roaming step: advance x/y along the angle at speed (sine table, fx32),
 * then bounce off the box selected by color (0xc0..0x100 x 0x40..0x80 for
 * color 1, 0..0x40 x 0x40..0x80 for color 0): a vertical wall mirrors the
 * angle (0x8000 - a), a horizontal one negates it, and the coordinate is
 * pinned just inside the wall. */

void dScMgBomroom_c::Bomb_StateInPen(int idx) {
    int xv;
    int yv;

    {
        fx16 cos = FX_CosIdx(mBombs[idx].angle >> 4);
        mBombs[idx].x += FX_MUL(cos, mBombs[idx].speed);
    }
    {
        fx16 sin = FX_SinIdx(mBombs[idx].angle >> 4);
        mBombs[idx].y += FX_MUL(sin, mBombs[idx].speed);
    }
    xv = mBombs[idx].x >> 12;
    yv = mBombs[idx].y >> 12;
    if (mBombs[idx].color != 0) {
        if (xv + BOMB_RADIUS > BOMROOM_FIELD_W) {
            mBombs[idx].angle = DEG(180) - mBombs[idx].angle;
            mBombs[idx].x = FX32_CONST(244);
        } else if (xv - BOMB_RADIUS < BOMROOM_RIGHT_PEN_X) {
            mBombs[idx].angle = DEG(180) - mBombs[idx].angle;
            mBombs[idx].x = FX32_CONST(204);
        }
        if (yv + BOMB_RADIUS > BOMROOM_PEN_BOTTOM_Y) {
            mBombs[idx].angle = -mBombs[idx].angle;
            mBombs[idx].y = FX32_CONST(116);
        } else if (yv - BOMB_RADIUS < BOMROOM_PEN_TOP_Y) {
            mBombs[idx].angle = -mBombs[idx].angle;
            mBombs[idx].y = FX32_CONST(76);
        }
    } else {
        if (xv + BOMB_RADIUS > BOMROOM_LEFT_PEN_X) {
            mBombs[idx].angle = DEG(180) - mBombs[idx].angle;
            mBombs[idx].x = FX32_CONST(52);
        } else if (xv - BOMB_RADIUS < 0) {
            mBombs[idx].angle = DEG(180) - mBombs[idx].angle;
            mBombs[idx].x = FX32_CONST(12);
        }
        if (yv + BOMB_RADIUS > BOMROOM_PEN_BOTTOM_Y) {
            mBombs[idx].angle = -mBombs[idx].angle;
            mBombs[idx].y = FX32_CONST(116);
        } else if (yv - BOMB_RADIUS < BOMROOM_PEN_TOP_Y) {
            mBombs[idx].angle = -mBombs[idx].angle;
            mBombs[idx].y = FX32_CONST(76);
        }
    }
}

void dScMgBomroom_c::Bomb_StateExploding(int i) {
    if (mBombs[i].exploded == 0)
        return;
    if (mBombs[i].frame != 0) return;
    if (mBombs[i].counter != 1) return;
    Sound::PlayBank2_2D(NCS_SE_MGS_BYOYOMI);
    mDispatchDelay = BOMROOM_BLAST_DELAY;
}

void dScMgBomroom_c::Bomb_StateChainDelay(int idx) {
    if (mBombs[idx].marchDelay != 0) {
        mBombs[idx].marchDelay--;
        if ((s16)mBombs[idx].marchDelay < 0)
            mBombs[idx].marchDelay = 0;
    } else {
        mBombs[idx].state = BOMB_EXPLODING;
        mBombs[idx].type = BOMB_TYPE_EXPLOSION;
        mBombs[idx].frame = 0;
        mBombs[idx].counter = 0;
    }
}

/* A held bomb follows the stylus less its grab offset, and overPen records
 * whether it is over its own pen. With nothing held (mHeldColor is 0xff) the
 * bomb goes back to state 1 instead. */

void dScMgBomroom_c::Bomb_StateHeld(int idx) {
    if (mHeldColor == BOMB_NONE_HELD) {
        mBombs[idx].state = BOMB_WALK;
        mBombs[idx].fuse += BOMB_FUSE_REFUND;
        Bomb_CheckSorted(idx);
        Bomb_CheckWrongPen(idx);
    } else {
        int old_x = mBombs[idx].x;
        int old_y = mBombs[idx].y;
        int cx, cy;
        u8 was;
        int t = gActivePlayerSlot;

        mBombs[idx].x = (gTouchInfo[t].x << 12) - mBombs[idx].grabX;
        mBombs[idx].y = (gTouchInfo[t].y << 12) - mBombs[idx].grabY;
        cx = old_x >> 12;
        cy = old_y >> 12;

        Bomb_PushApart(idx);

        {
            int t2 = gActivePlayerSlot;
            mBombs[idx].x = (gTouchInfo[t2].x << 12) - mBombs[idx].grabX;
            mBombs[idx].y = (gTouchInfo[t2].y << 12) - mBombs[idx].grabY;
        }

        was = mBombs[idx].overPen;
        if (mBombs[idx].color != 0) {
            if (cx > BOMROOM_RIGHT_PEN_X && cy > BOMROOM_PEN_TOP_Y && cy < BOMROOM_PEN_BOTTOM_Y) {
                mBombs[idx].overPen = 1;
            } else {
                mBombs[idx].overPen = 0;
            }
        } else {
            if (cx < BOMROOM_LEFT_PEN_X && cy > BOMROOM_PEN_TOP_Y && cy < BOMROOM_PEN_BOTTOM_Y) {
                mBombs[idx].overPen = 1;
            } else {
                mBombs[idx].overPen = 0;
            }
        }

        if (was == 0 && mBombs[idx].overPen != 0) {
            PlayBank2AtScreenX(NCS_SE_MGS_BOMEREA, mBombs[idx].x);
        }

        mBombs[idx].dragSound = Sound_KeepLoopingWithTrackParams(mBombs[idx].dragSound, NCS_SEQARC_SYSTEM, NCS_SE_MGS_BOMDRAG, BOMROOM_BOMB_SOUND_TRACK, 0, 0,
                                              ScreenXToPan(mBombs[idx].x), 0);
        mBombs[idx].prevX = mBombs[idx].x;
        mBombs[idx].prevY = mBombs[idx].y;
    }
}

/* While the bomb's fuse runs it counts down (unless mFusesFrozen is
 * set) and the bomb moves along its angle; once it reaches 0 the bomb goes
 * to state 4 and OnBombExploded takes over. */

void dScMgBomroom_c::Bomb_StateWalk(int idx) {
    if (mBombs[idx].fuse != 0) {
        if (mFusesFrozen == 0) {
            mBombs[idx].fuse--;
        }
        if ((short)mBombs[idx].fuse < 0) {
            mBombs[idx].fuse = 0;
        }
        if (mBombs[idx].fuse <= BOMB_FUSE_LOW_FRAMES) {
            mBombs[idx].type = BOMB_TYPE_FUSE_LOW;
        }
    } else {
        mBombs[idx].fuse = 0;
        mBombs[idx].state = BOMB_EXPLODING;
        mBombs[idx].type = BOMB_TYPE_EXPLOSION;
        mBombs[idx].frame = 0;
        mBombs[idx].counter = 0;
        mBombs[idx].pen = 0;
        mBombs[idx].exploded = 1;
        OnBombExploded(idx);
        return;
    }

    if (mFusesFrozen != 0) {
        return;
    }

    {
        fx16 cos = FX_CosIdx(mBombs[idx].angle >> 4);
        mBombs[idx].x += FX_MUL(cos, mBombs[idx].speed);
    }
    {
        fx16 sin = FX_SinIdx(mBombs[idx].angle >> 4);
        mBombs[idx].y += FX_MUL(sin, mBombs[idx].speed);
    }
    Bomb_PushApart(idx);
    Bomb_CheckGrab(idx);
    mBombs[idx].prevX = mBombs[idx].x;
    mBombs[idx].prevY = mBombs[idx].y;
}

void dScMgBomroom_c::Bomb_StateWaiting(int i) {
    if (mBombs[i].marchDelay != 0) {
        mBombs[i].marchDelay--;
    } else {
        mBombs[i].visible = 1;
        mBombs[i].type = 1;
        mBombs[i].state = BOMB_WALK;
    }
}

/* Per-frame bomb pass: with no touch, nothing is held (mHeldColor = 0xff);
 * then every live bomb runs its state handler from the pointer-to-member
 * table sBomroomBombStateTable, indexed by its state, and Bomb_Animate. */

extern PMF sBomroomBombStateTable[];
void dScMgBomroom_c::UpdateBombs() {
    if (gTouchInfo[gActivePlayerSlot].held == 0)
        mHeldColor = BOMB_NONE_HELD;
    int i;
    for (i = 0; i < BOMROOM_NUM_BOMBS; i++) {
        u8 flag;
        flag = mBombs[i].active;
        if (flag != 0) {
            (this->*sBomroomBombStateTable[mBombs[i].state])(i);
            Bomb_Animate(i);
        }
    }
}

/* Spawner: once mSpawnDelay runs out, picks a step from the spawn
 * count mSpawnCount, drops that many new bombs into free records with a
 * random color and angle, and reloads the delay from
 * sBomroomSpawnDelays. */
void dScMgBomroom_c::SpawnBombs() {
    if (mSpawnDelay != 0) {
        mSpawnDelay--;
        if ((s16)mSpawnDelay < 0)
            mSpawnDelay = 0;
        return;
    }

    int stage = 0;
    if (mSpawnCount >= SPAWN_STAGE_12_AT)
        stage = SPAWN_STAGE_12;
    else if (mSpawnCount >= SPAWN_STAGE_11_AT)
        stage = SPAWN_STAGE_11;
    else if (mSpawnCount >= SPAWN_STAGE_10_AT)
        stage = SPAWN_STAGE_10;
    else if (mSpawnCount >= SPAWN_STAGE_9_AT)
        stage = SPAWN_STAGE_9;
    else if (mSpawnCount >= SPAWN_STAGE_8_AT)
        stage = SPAWN_STAGE_8;
    else if (mSpawnCount >= SPAWN_STAGE_7_AT)
        stage = SPAWN_STAGE_7;
    else if (mSpawnCount >= SPAWN_STAGE_6_AT)
        stage = SPAWN_STAGE_6;
    else if (mSpawnCount >= SPAWN_STAGE_5_AT)
        stage = SPAWN_STAGE_5;
    else if (mSpawnCount >= SPAWN_STAGE_4_AT)
        stage = SPAWN_STAGE_4;
    else if (mSpawnCount >= SPAWN_STAGE_3_AT)
        stage = SPAWN_STAGE_3;
    else if (mSpawnCount >= SPAWN_STAGE_2_AT)
        stage = SPAWN_STAGE_2;
    else if (mSpawnCount >= SPAWN_STAGE_1_AT)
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
        hatch = (mSpawnHatchFlip & 1) + 1;
        mSpawnHatchFlip ^= 1;
        step = SPAWN_WIDE_STEP;
    }
    if (stage == SPAWN_STAGE_8) {
        int bit = mSpawnHatchFlip & 1;
        count = bit + SPAWN_TWO;
        mSpawnHatchFlip ^= 1;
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
        hatch = (mSpawnHatchFlip & 1) + 1;
        mSpawnHatchFlip ^= 1;
        step = SPAWN_NARROW_STEP;
    }
    if (stage >= SPAWN_STAGE_12) {
        count = SPAWN_STAGE_12_COUNT;
        step = SPAWN_NARROW_STEP;
    }

    for (int i = 0; i < count; i++) {
        for (int j = 0; j < BOMROOM_NUM_BOMBS; j++) {
            if (mBombs[j].active == 0) {
                mBombs[j].active = 1;
                mBombs[j].state = BOMB_WAITING;
                mBombs[j].substate = 0;
                mBombs[j].lineSlot = 0;
                mBombs[j].exploded = 0;
                mBombs[j].x = FX32_CONST(128);
                mBombs[j].marchDelay = SPAWN_MARCH_DELAY;
                mBombs[j].fuse = BOMB_FUSE_FRAMES;
                /* The color is BOMROOM_RAND(2) rolled into rnd first: the
                   ROM computes the color's address after the roll, and
                   the macro inside the store computes it before. */
                u32 rnd = RandomIntInternal(&gMinigameRng.value);
                mBombs[j].color = (((rnd >> 16) & BOMROOM_RAND_MASK) * 2) >> 15;
                mBombs[j].speed = BOMB_WALK_SPEED;
                mBombs[j].dragSound = 0;
                if (stage == 0) {
                    mBombs[j].color = 1;
                    HatchPanel_Activate(0);
                }
                if (stage <= 1) {
                    mBombs[j].angle = (BOMROOM_RAND(SPAWN_JITTER_STEPS) << 12) + SPAWN_TOP_ANGLE;
                    mBombs[j].y = 0;
                } else if (hatch != 0) {
                    if (hatch == 1) {
                        mBombs[j].angle = step * i + SPAWN_TOP_ANGLE;
                        mBombs[j].y = 0;
                        HatchPanel_Activate(0);
                    } else {
                        mBombs[j].angle = step * i + SPAWN_BOTTOM_ANGLE;
                        mBombs[j].y = FX32_CONST(184);
                        HatchPanel_Activate(1);
                    }
                } else if (mSpawnCount & 1) {
                    if (step != 0)
                        mBombs[j].angle = step * (i >> 1) + SPAWN_TOP_ANGLE_ODD;
                    else
                        mBombs[j].angle = (BOMROOM_RAND(SPAWN_JITTER_STEPS) << 12) + SPAWN_TOP_ANGLE;
                    mBombs[j].y = 0;
                    HatchPanel_Activate(0);
                } else {
                    if (step != 0)
                        mBombs[j].angle = step * (i >> 1) + SPAWN_BOTTOM_ANGLE_ODD;
                    else
                        mBombs[j].angle = (BOMROOM_RAND(SPAWN_JITTER_STEPS) << 12) + SPAWN_BOTTOM_ANGLE;
                    mBombs[j].y = FX32_CONST(184);
                    HatchPanel_Activate(1);
                }
                mSpawnCount++;
                break;
            }
        }
    }
    mSpawnDelay = sBomroomSpawnDelays[stage];
}

void dScMgBomroom_c::HideExplodedBombs() {
    int i;
    for (i = 0; i < BOMROOM_NUM_BOMBS; i++) {
        if (mBombs[i].active != 0) {
            if (mBombs[i].state == BOMB_MARCH)
                mBombs[i].visible = 0;
        }
    }
}

/* Zeroes all 0x70 mBombs records: 11 words, 4
 * halfwords and 10 bytes each. */
void dScMgBomroom_c::ClearBombs() {
    int i;
    for (i = 0; i < BOMROOM_NUM_BOMBS; i++) {
        mBombs[i].x = 0;
        mBombs[i].y = 0;
        mBombs[i].grabX = 0;
        mBombs[i].grabY = 0;
        mBombs[i].speed = 0;
        mBombs[i].unusedX = 0;
        mBombs[i].unusedY = 0;
        mBombs[i].prevX = 0;
        mBombs[i].prevY = 0;
        mBombs[i].sound = 0;
        mBombs[i].dragSound = 0;
        mBombs[i].angle = 0;
        mBombs[i].counter = 0;
        mBombs[i].marchDelay = 0;
        mBombs[i].fuse = 0;
        mBombs[i].type = 0;
        mBombs[i].frame = 0;
        mBombs[i].color = 0;
        mBombs[i].state = BOMB_WAITING;
        mBombs[i].active = 0;
        mBombs[i].substate = 0;
        mBombs[i].visible = 0;
        mBombs[i].pen = 0;
        mBombs[i].lineSlot = 0;
        mBombs[i].exploded = 0;
    }
}

void dScMgBomroom_c::RoundEnd_Finish() {
    int j;

    UpdateBombs();

    if (mStateTimer != 0) {
        (mStateTimer)--;
        if ((s16)mStateTimer < 0)
            mStateTimer = 0;
        return;
    }

    for (j = 0; j < BOMROOM_NUM_BOMBS; j++) {
        if (mBombs[j].active == BOMB_ACTIVE_COUNTED) {
            if (mBombs[j].state == BOMB_MARCH
             && mBombs[j].substate == BOMB_MARCH_LINED_UP) {
                mBombs[j].active = 0;
                mBombs[j].visible = 0;
            }
        }
    }

    if (mBlastPen != 0) {
        mStateTimer = BOMROOM_BLAST_DELAY;
        mSceneState = ROUND_GAME_OVER;
        mSubState = 0;
        Mg_SubmitScore(mTallyCount + Mg_GetSubmittedScore());
    } else {
        Mg_SubmitScore(mTallyCount + Mg_GetSubmittedScore());
        mSceneState = ROUND_PLAY;
        mSubState = 0;
        mBlastPen = 0;
        mFusesFrozen = 0;
    }
    mShowTally = 0;
    mTallyCount = 0;
    SetBg0Offset(0, 0);
}

void dScMgBomroom_c::RoundEnd_Tally() {
    int found;
    int j;

    UpdateBombs();

    if (mStateTimer != 0) {
        (mStateTimer)--;
        if ((s16)mStateTimer > 0)
            return;
        mStateTimer = 0;
        mTallyDelay = BOMROOM_TALLY_DELAY;
        if (AnyBombMarching() != 0) {
            mBg2State = BG2_LIFT_RAISE;
            Sound::PlayBank2_2D(NCS_SE_MGS_ELEVAT0);
        }
        return;
    }

    if (mTallyDelay != 0) {
        (mTallyDelay)--;
        return;
    }

    found = 0;
    j = 0;
    do {
        if (mBombs[j].active == 1 && mBombs[j].state == BOMB_MARCH && mBombs[j].substate == BOMB_MARCH_LINED_UP)
            found = j + 1;
        j++;
    } while (j < BOMROOM_NUM_BOMBS);

    (mTallyTick)++;
    if (mTallyTick < BOMROOM_TALLY_TICKS)
        return;

    if (found != 0) {
        mBombs[found - 1].active = BOMB_ACTIVE_COUNTED;
        mTallyTick = 0;
        (mTallyCount)++;
        Sound::PlayBank2_2D(NCS_SE_MGS_TOUCH2);
    } else {
        mTallyTick = 0;
        mStateTimer = BOMROOM_TALLY_END_DELAY;
        mSubState = ROUND_END_FINISH;
    }
}

int dScMgBomroom_c::AnyBombMarching() {
    int i;
    i = 0;
    do {
        if (mBombs[i].active == 1 && mBombs[i].state == BOMB_MARCH)
            return 1;
        i++;
    } while (i < BOMROOM_NUM_BOMBS);
    return 0;
}

void dScMgBomroom_c::RoundEnd_WaitLinedUp() {
    UpdateBombs();
    int c4 = 0;
    int c2 = 0;
    int i = 0;
    do {
        if (mBombs[i].active != 0 && mBombs[i].state == BOMB_MARCH) {
            unsigned char v = mBombs[i].substate;
            if (v != BOMB_MARCH_OFFSCREEN) c2++;
            if (v != BOMB_MARCH_LINED_UP) c4++;
        }
        i++;
    } while (i < BOMROOM_NUM_BOMBS);
    if (c2 == 0 && mBg2State == BG2_LIFT_IDLE) {
        CheckColorComplete();
    }
    if (c4 != 0) return;
    TopDoor_Close();
    mStateTimer = BOMROOM_LINEUP_DELAY;
    mSubState = ROUND_END_TALLY;
    mShowTally = 1;
}

void dScMgBomroom_c::RoundEnd_StartMarch() {
    int flag;
    int count;
    int i;

    UpdateBombs();

    if (mStateTimer != 0) {
        (mStateTimer)--;
        if ((s16)mStateTimer < 0)
            mStateTimer = 0;
        return;
    }

    if (mBlastPen != 0) {
        flag = 0;
        count = 0;
        i = 0;
        do {
            if (mBombs[i].active != 0 && mBombs[i].state != BOMB_MARCH) {
                mBombs[i].state = BOMB_MARCH;
                mBombs[i].substate = 0;
                mBombs[i].speed = FX32_CONST(4);
                if (mBombs[i].color != 0)
                    flag = 1;
                count++;
            }
            i++;
        } while (i < BOMROOM_NUM_BOMBS);
        if (count != 0) {
            Sound::PlayBank2_2D(NCS_SE_MGS_BWHIST);
            if (mBlastPen == 1) {
                PenGate_Open(0);
                PenGate_Open(1);
            } else {
                PenGate_Open(flag);
            }
        }
    } else {
        i = 0;
        do {
            if (mBombs[i].active != 0 && mBombs[i].state == BOMB_IN_PEN) {
                if (mWinColor == mBombs[i].color) {
                    mBombs[i].state = BOMB_MARCH;
                    mBombs[i].substate = 0;
                    mBombs[i].speed = FX32_CONST(4);
                }
            }
            i++;
        } while (i < BOMROOM_NUM_BOMBS);
        Sound::PlayBank2_2D(NCS_SE_MGS_BWHIST);
        PenGate_Open(mWinColor);
    }
    mSubState = 1;
}

void dScMgBomroom_c::Round_StateGameOver() {
    if (mStateTimer == 0)
        return;
    mStateTimer -= 1;
    if ((s16)mStateTimer > 0)
        return;
    mStateTimer = 0;
    Mg_SetSharedState(MG_STATE_RESULTS);
    mPromptEnabled = 0;
}

/* Runs the mSubState sub-state through the pointer-to-member table
 * sBomroomRoundEndTable, then the three per-frame passes. */

extern "C" PMFv sBomroomRoundEndTable[];
void dScMgBomroom_c::Round_StateEnd() {
    (this->*sBomroomRoundEndTable[mSubState])();
    HatchPanel_UpdateAll();
    PenGate_UpdateAll();
    TopDoor_Update();
}

void dScMgBomroom_c::Round_StatePlay() {
    HatchPanel_UpdateAll();
    SpawnBombs();
    UpdateBombs();
    CountSortedBombs();
}

void dScMgBomroom_c::Round_StateStart() {
    if (mPromptBlinkCount == 0) { mPromptEnabled = 1; mPromptBlinkCount = 1; mPromptBlinkTimer = 0; }
    mSceneState = ROUND_PLAY;
}

void dScMgBomroom_c::Round_StateSetup() {
    HatchPanel_ShowAll();
    PenGate_ShowAll();
    TopDoor_Show();
    mSceneState = ROUND_START;
}

/* Resets the round: clears every bomb record and the round counters
 * from mSpawnCount to mSpawnHatchFlip, then runs the other reset helpers. */

void dScMgBomroom_c::ResetRound() {
    ClearBombs();
    mSpawnDelay = 0;
    mUnusedTimerA = 0;
    mUnusedTimerB = 0;
    mHeldColor = BOMB_NONE_HELD;
    mUnusedFlag = 0;
    mTallyTick = 0;
    mBlastPen = 0;
    mSpawnCount = 0;
    mDispatchDelay = 0;
    mShowTally = 0;
    mFusesFrozen = 0;
    mSpawnHatchFlip = 0;
    Mg_SubmitScore(0);
    HatchPanel_HideAll();
    PenGate_HideAll();
    TopDoor_Hide();
    Marker_HideAll();
    ResetBg2Lift();
    SetRoundOver();
}

/* Slot 18 override of dScMgBase_c::StartRound(int); the signature
 * repeats the base declaration exactly, or mwcc appends a slot instead of
 * overriding. */
void dScMgBomroom_c::StartRound(int /* arg */) {
    ResetRound();
    mTallyCount = 0;
    mSceneState = ROUND_SETUP;
    G2_SetBlendAlpha(1, BOMROOM_BLEND_PLANE2, BOMROOM_BLEND_EV1, BOMROOM_BLEND_EV2);
    SetBg0Offset(0, 0);
}

s32 dScMgBomroom_c::Render()
{
    Bomroom_DrawScore();
    PenGate_DrawAll();
    TopDoor_Draw();
    DrawRemaining();
    DrawBombs();
    HatchPanel_DrawAll();
    Marker_DrawAll();
    DrawRoundOver();
    return 1;
}

/* Waits out mDispatchDelay, then runs the round state mSceneState from
 * the pointer-to-member table sBomroomRoundStateTable and steps the sprite
 * records and the BG2 offset. */
extern "C" PMFv sBomroomRoundStateTable[];
s32 dScMgBomroom_c::Behavior()
{
    if (mDispatchDelay != 0) {
        mDispatchDelay--;
        if ((s16)mDispatchDelay <= 0)
            mDispatchDelay = 0;
    } else {
        (this->*sBomroomRoundStateTable[mSceneState])();
        Marker_UpdateAll();
        UpdateBg2Lift();
    }
    return 1;
}

/* Loads the main- and sub-screen backgrounds, palettes and object
 * graphics, sets the blend, then resets the round into state 1. */
s32 dScMgBomroom_c::InitResources() {
    char *b;
    /* The ROM spills the BG fill value through the stack (strh/ldrh at sp)
       before MIi_CpuClear16. A plain u16 compiles InitResources to 0x328
       against the ROM's 0x330; no non-volatile spelling is known (the same
       spill as Message.cpp's MIi_CpuClear32 fills). */
    volatile u16 fill;
    void *f;
    void *arc;

    gMainScreenLayers |= DISPLAY_LAYER_BG3;
    G2_SetBG3Priority(BOMROOM_BG3_PRIORITY_MAIN);
    G2_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9000,
                         GX_BG_CHARBASE_0x10000);

    f = LoadFile(ASSET_D_2D_MG_BG_BOMROOM_NCG_BIN);
    DecompressLZ16(f, (void *)((int)G2_GetBG3CharPtr() + BOMROOM_BG3_CHAR_OFFSET));
    Deallocate(f);

    f = LoadFile(ASSET_D_2D_MG_BG_BOMROOM_NCL_BIN);
    GX_LoadBGPltt(f, BOMROOM_BG_PLTT_OFFSET, BOMROOM_BG_PLTT_BYTES);
    Deallocate(f);

    f = LoadFile(ASSET_D_2D_MG_BG_BOMROOM_UP_NSC_BIN);
    GX_LoadBG3Scr(f, 0, BOMROOM_SCREEN_BYTES);
    Deallocate(f);

    gMainScreenLayers |= DISPLAY_LAYER_BG2;
    G2_SetBG2Priority(1);
    G2_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x512, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xa000,
                         GX_BG_CHARBASE_0x10000);

    f = LoadFile(ASSET_D_2D_ELEVATOR_NSC_BIN);
    b = (char *)G2_GetBG2ScrPtr();
    fill = BOMROOM_ELEVATOR_FILL;
    MI_CpuFill16(b, fill, BOMROOM_ELEVATOR_FILL_BYTES);
    GX_LoadBG2Scr(f, 0, BOMROOM_SCREEN_BYTES);
    Deallocate(f);

    gMainScreenLayers |= DISPLAY_LAYER_BG0;
    G2_SetBG0Priority(0);
    G2_SetBG0Control(GX_BG_SCRSIZE_TEXT_512x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xb000,
                     GX_BG_CHARBASE_0x10000, GX_BG_EXTPLTT_01);

    f = LoadFile(ASSET_D_2D_BLUE_SHADOW_NSC_BIN);
    GX_LoadBG0Scr(f, 0, BOMROOM_SCREEN_BYTES);
    Deallocate(f);

    f = LoadFile(ASSET_D_2D_LIGHT_UP_NSC_BIN);
    GX_LoadBG0Scr(f, BOMROOM_SCREEN_BYTES, BOMROOM_SCREEN_BYTES);
    Deallocate(f);

    G2_SetBlendAlpha(1, BOMROOM_BLEND_PLANE2, BOMROOM_BLEND_EV1, BOMROOM_BLEND_EV2);

    arc = LoadFile(ASSET_D_2D_MG_BOMROOM_NCG_BIN);
    f = LoadFile(ASSET_D_2D_MG_BOMROOM_NCL_BIN);
    DecompressLZ16(arc, G2_GetOBJCharPtr());
    GX_LoadOBJPltt(f, 0, BOMROOM_OBJ_PLTT_BYTES);

    gSubScreenLayers |= DISPLAY_LAYER_BG3;
    G2S_SetBG3Priority(1);
    G2S_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x1000,
                          GX_BG_CHARBASE_0x10000);

    {
        void *f7 = LoadFile(ASSET_D_2D_MG_BG_BOMROOM_NCG_BIN);
        DecompressLZ16(f7, (char *)G2S_GetBG3CharPtr() + BOMROOM_BG3_CHAR_OFFSET);
        Deallocate(f7);

        f7 = LoadFile(ASSET_D_2D_MG_BG_BOMROOM_NCL_BIN);
        GXS_LoadBGPltt(f7, BOMROOM_BG_PLTT_OFFSET, BOMROOM_BG_PLTT_BYTES);
        Deallocate(f7);

        f7 = LoadFile(ASSET_D_2D_MG_BG_BOMROOM_DOWN_NSC_BIN);
        GXS_LoadBG3Scr(f7, 0, BOMROOM_SCREEN_BYTES);
        Deallocate(f7);

        DecompressLZ16(arc, G2S_GetOBJCharPtr());
        GXS_LoadOBJPltt(f, 0, BOMROOM_OBJ_PLTT_BYTES);
        Deallocate(arc);
        Deallocate(f);
    }

    ResetRound();
    HatchPanel_ShowAll();
    PenGate_ShowAll();
    TopDoor_Show();
    mSceneState = ROUND_START;
    mTallyCount = 0;
    Mg_SetTopScreenYOffset(BOMROOM_TOP_SCREEN_Y_OFFSET);
    Mg_SubmitScore(0);
    return 1;
}

void *dScMgBomroom_c_classInit() {
    return new dScMgBomroom_c;
}

BaseSpawnInfo<void> g_profile_MG_BOMROOM = {dScMgBomroom_c_classInit, 0x172, 0x172};

/* The seven state tables. mwcc emits __sinit_d_s_mg_bomroom.cpp from these
 * definitions: each entry is one pointer-to-member, copied from the {fn, 0}
 * constant mwcc emits for each &dScMgBomroom_c:: initializer. Round and
 * round-end take no argument; the other five take the slot. */
extern "C" PMFv sBomroomRoundStateTable[5] = {
    &dScMgBomroom_c::Round_StateSetup,    &dScMgBomroom_c::Round_StateStart,
    &dScMgBomroom_c::Round_StatePlay,     &dScMgBomroom_c::Round_StateEnd,
    &dScMgBomroom_c::Round_StateGameOver,
};
extern "C" PMFv sBomroomRoundEndTable[4] = {
    &dScMgBomroom_c::RoundEnd_StartMarch,
    &dScMgBomroom_c::RoundEnd_WaitLinedUp,
    &dScMgBomroom_c::RoundEnd_Tally,
    &dScMgBomroom_c::RoundEnd_Finish,
};
PMF sBomroomBombStateTable[7] = {
    &dScMgBomroom_c::Bomb_StateWaiting,   &dScMgBomroom_c::Bomb_StateWalk,
    &dScMgBomroom_c::Bomb_StateHeld,      &dScMgBomroom_c::Bomb_StateChainDelay,
    &dScMgBomroom_c::Bomb_StateExploding, &dScMgBomroom_c::Bomb_StateInPen,
    &dScMgBomroom_c::Bomb_StateMarch,
};
extern "C" PMF sBomroomBombMarchTable[5] = {
    &dScMgBomroom_c::BombMarch_ToGate,    &dScMgBomroom_c::BombMarch_Exit,
    &dScMgBomroom_c::BombMarch_Offscreen, &dScMgBomroom_c::BombMarch_ToLine,
    &dScMgBomroom_c::BombMarch_LinedUp,
};
extern "C" PMF sBomroomHatchPanelStateTable[4] = {
    &dScMgBomroom_c::HatchPanel_StateIdle,
    &dScMgBomroom_c::HatchPanel_StateAnimate,
    &dScMgBomroom_c::HatchPanel_StateHeld,
    &dScMgBomroom_c::HatchPanel_StateRevert,
};
extern "C" PMF sBomroomPenGateStateTable[4] = {
    &dScMgBomroom_c::PenGate_StateShut,
    &dScMgBomroom_c::PenGate_StateOpening,
    &dScMgBomroom_c::PenGate_StateHold,
    &dScMgBomroom_c::PenGate_StateClosing,
};
extern "C" PMF sBomroomTopDoorStateTable[4] = {
    &dScMgBomroom_c::TopDoor_StateShut,
    &dScMgBomroom_c::TopDoor_StateOpening,
    &dScMgBomroom_c::TopDoor_StateOpen,
    &dScMgBomroom_c::TopDoor_StateClosing,
};

int sCardSelectLocked[3];
