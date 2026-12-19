//cpp
/* The destructor is declared first in the class header, so this TU owns the
 * key function and emits dScMgPachinko2_c's vtable and RTTI; the ROM's own
 * copies live in ov006 .data, and these are discarded at link time.
 *
 * Functions run in ROM order here, lowest address first, under `#pragma
 * defer_codegen off`. Do not reorder. Each optimisation pragma sits in its
 * own push/pop bracket around the one member that needs it.
 *
 * The scene's three PMF state tables dispatch on this class: cups at
 * sPachinko2CupStateTable (5 states on the two 0x20 records at 0x5620), balls at
 * sPachinko2BallStateTable (8 states on mBalls[]), paddles at
 * sPachinko2PaddleStateTable (15 states on the three 0x40 records at 0x5260). The
 * descriptor records they are built from live at data_ov006_0213da*; the
 * runtime copies are made by __sinit_ov006_02131cd0.
 *
 * leftovers:
 * - PlotSubBg2Pixels keeps an unused receiver: every call passes the
 *   scene in r0 and the body only uses (a1, a2, a3). Memberized with the
 *   others for the uniform call shape.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum dScMgPachinko2_c_AssetId {
    ASSET_D_2D_HEI_TOP_DOWN_NSC_BIN = 0x0005,
    ASSET_D_2D_MG_BG_PACHINKO_DOWN_NCG_BIN = 0x005c,
    ASSET_D_2D_MG_BG_PACHINKO_DOWN_NCL_BIN = 0x005d,
    ASSET_D_2D_MG_BG_PACHINKO_DOWN_NSC_BIN = 0x005e,
    ASSET_D_2D_MG_BG_PACHINKO_UP_NCG_BIN = 0x005f,
    ASSET_D_2D_MG_BG_PACHINKO_UP_NCL_BIN = 0x0060,
    ASSET_D_2D_MG_BG_PACHINKO_UP_NSC_BIN = 0x0061,
    ASSET_D_2D_MG_PACHINKO_NCG_BIN = 0x00e0,
    ASSET_D_2D_MG_PACHINKO_NCL_BIN = 0x00e1
};

#pragma defer_codegen off

#include "types.h"
#include "OamAttr.h"
#include "nitro/hw/registers.h"
#include "cstd.h"
#include "dScMgPachinko2_c.h"
#include "SpawnInfo.h"
#include "PlayerInput.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "nitro/gx/gx_load.h"
#include "nitro/gx/gx_bgcnt.h"
#include "nitro/gx/g2.h"
#include "LevelRng.h"
#include "math/CalcLib.h"
#include "nitro/mi/memory.h"
#include "sound_data.h"
#include "mg_banner_ids.h"

/* Behavior's phase (mPhase) */
#define PACHINKO2_SETUP   0
#define PACHINKO2_PLAY    1
#define PACHINKO2_TIME_UP 2
#define PACHINKO2_RESULTS 3

/* Table sizes: the arrays live in dScMgPachinko2_c.h. */
#define PACHINKO2_NUM_CUPS    2
#define PACHINKO2_NUM_PADDLES 3
#define PACHINKO2_NUM_BALLS   48
#define PACHINKO2_NUM_POPUPS  16
#define PACHINKO2_NUM_SPARKS  16

/* mLaneConfig picks one of six paddle layouts; these four change the pattern. */
#define PACHINKO2_NUM_LANE_CONFIGS 6
#define PACHINKO2_LANES_ORBIT      1
#define PACHINKO2_LANES_BOX        3
#define PACHINKO2_LANES_WEAVE      4
#define PACHINKO2_LANES_CROSS      5

#define PACHINKO2_FRAMES_PER_SECOND 60
#define PACHINKO2_ROUND_SECONDS     30 /* StartCountdown */
#define PACHINKO2_END_DELAY         64 /* mEndTimer once the round is over */
#define PACHINKO2_MAX_LEVEL         9998 /* mLevel clamp */
#define PACHINKO2_FIRST_BALL_DELAY  16 /* mNextBallDelay when the round starts */
#define PACHINKO2_COUNT_SOUND_2_ABOVE 10 /* countdown above this ticks COUNT_TIMER_2 */
#define PACHINKO2_COUNT_SOUND_1_ABOVE 3  /* above this, COUNT_TIMER_1; else COUNT_TIMER_0 */

/* Screen layout, px. */
#define PACHINKO2_CENTER_X 128
#define PACHINKO2_LAUNCH_X 128   /* where balls are launched from */
#define PACHINKO2_LAUNCH_Y 32
#define PACHINKO2_LAUNCH_RADIUS 6 /* a ball this close to the launch point has not been pulled yet */

/* Sub-screen BG2 holds the aim line: 4bpp, 8x8 tiles. */
#define PACHINKO2_BG2_BYTES       0x6000
#define PACHINKO2_TILE_PIXEL_MASK 7
#define PLOT_DOT_SIZE             2 /* PlotSubBg2Pixels draws a 2x2 dot */
#define AIM_NUM_SEGMENTS          2
#define AIM_LEFT_PIVOT_X          0x6c
#define AIM_RIGHT_PIVOT_X         0x94
#define AIM_PIVOT_Y               0x22
#define AIM_LINE_OFFSET           4
#define AIM_LINE_COLOR            2 /* pixel value written into the 4bpp tile */

/* Resource loading in Init-time helpers. */
#define PACHINKO2_BG_PLTT_OFFSET 0x60
#define PACHINKO2_BG_PLTT_BYTES  0x1a0
#define PACHINKO2_SCREEN_BYTES   0x800 /* one 32x32 BG screen */
#define PACHINKO2_OBJ_PLTT_BYTES 0x100
#define PACHINKO2_SCREEN_ROWS    24
#define PACHINKO2_SCREEN_COLS    32

/* A random 0 or 1. */
#define PACHINKO_COIN_FLIP() PACHINKO_RAND(2)

/* Cups: the two catchers at the bottom. */
#define CUP_NO_LAST_MOVE      0xff
#define CUP_SENSE_HALF_WIDTH  0x18 /* a ball this close (px) to a cup triggers a hop */
#define CUP_SENSE_DEPTH       0x40
#define CUP_HOP_START_VX      FX32_CONST(1.5)
#define CUP_IDLE_FRAME        0x10
#define CUP_LEFT_ONE_IN       4    /* the decision hops left when this roll gives 0 */
#define CUP_MAX_HOPS          6
#define CUP_MAX_REPEATS       2    /* the same kind of move twice in a row forces a change */
#define CUP_ANIM_TICKS        4
#define CUP_LAND_STEPS        3
#define CUP_HOP_ANIM_STEPS    6
#define CUP_WAIT_STEPS        8
#define CUP_WAIT_ALT_STEPS    7
#define CUP_PHASE_SETTLE      2 /* heading for the rest position */
#define CUP_STOPS_SLOW        2 /* offsets into the Left/RightStops tables: edge, slow-down, rest */
#define CUP_STOPS_REST        4
#define CUP_HOP_MIN_VX        FX32_CONST(0.5)
#define CUP_HOP_ACCEL         0x80
#define CUP_BOUNCE_VX         FX32_CONST(1)

/* Score popups and sparks. */
#define POPUP_GRAVITY      0x200
#define POPUP_SETTLE_LIFE  0x30
#define POPUP_Y_OFFSET     72
#define POPUP_LIFE_FRAMES  0x40
#define SPARK_HOLD_TICKS   8
#define SPARK_NUM_FRAMES   4

/* Paddles (the clouds that carry the balls). */
#define PADDLE_THIRD_BIT          2
#define PADDLE_FLY_AWAY_DELAY     136
#define PADDLE_GATHER_DELAY       64
#define PADDLE_HIT_HALF_WIDTH     0x30
#define PADDLE_HIT_DEPTH          8
#define PADDLE_CATCH_HALF_WIDTH   0x10
#define PADDLE_BOUNCE_HALF_WIDTH  0x20
#define PADDLE_BOUNCE_VX          FX32_CONST(1.5)
#define PADDLE_FLY_GRAVITY        0x20
#define PADDLE_FLY_ACCEL          0x80
#define PADDLE_OFFSCREEN_Y        0x120
#define PADDLE_DROP_INTERVAL      48
#define PADDLE_GATHER_TOLERANCE   3
#define PADDLE_FIRST_DROP_DELAY   64
#define PADDLE_ODD_DROP_EXTRA     32
#define PADDLE_RISE_DECEL         0x100
#define PADDLE_RISE_DELAY         16
#define PADDLE_SWING_ACCEL        0x200
#define PADDLE_SWING_VX_LIMIT     FX32_CONST(1.5)
#define PADDLE_SWING_START_VX     FX32_CONST(1)
#define PADDLE_SWING_DELAY        64
#define PADDLE_HOME_TOLERANCE     2
#define PADDLE_FALL_GRAVITY       0x200
#define PADDLE_GROUND_Y           0xa0
#define PADDLE_KNOCK_SLOW_DEPTH   0x40
#define PADDLE_KNOCK_SLOW_VY      FX32_CONST(1)
#define PADDLE_KNOCK_DEPTH        0x60
#define PADDLE_HITS_TO_KNOCK_DOWN 4
#define PADDLE_SPAWN_DELAY        32
#define PADDLE_RIGHT_TURN_X       0xe0
#define PADDLE_LEFT_TURN_X        0x20
#define PADDLE_TURN_DELAY         64
#define PADDLE_SPEED_CAP          FX32_CONST(0.75)
#define PADDLE_LOOP_SPEED_CAP     FX32_CONST(1)
#define PADDLE_BRAKE_FLOOR        FX32_CONST(0.25) /* braking stops below this speed */
#define PADDLE_BRAKE              8
#define PADDLE_LOOP_ACCEL         0x80
#define PADDLE_CROSS_VACCEL       0x10
#define PADDLE_CROSS_HACCEL       0x20
#define PADDLE_CROSS_VRETURN      0x30
#define PADDLE_WEAVE_VACCEL       0xc
#define PADDLE_ORBIT_RADIUS       80
#define PADDLE_BOX_STEP_UP        2 /* box-loop step that moves toward PADDLE_BOX_TOP_Y */
#define PADDLE_BOX_BOTTOM_BRAKE_Y 0x60
#define PADDLE_BOX_BOTTOM_Y       0x40
#define PADDLE_BOX_TOP_BRAKE_Y    0xa0
#define PADDLE_BOX_TOP_Y          0xc0
#define PADDLE_SWEEP_ACCEL        0x80
#define PADDLE_SWEEP_JITTER_STEPS 8
#define PADDLE_SWEEP_JITTER_UNIT  3
#define PADDLE_DESCEND_END_VX     FX32_CONST(0.78125)
#define PADDLE_DESCEND_BRAKE      0x20
#define PADDLE_ENTER_VX           0x200
#define PADDLE_ORBIT_ENTER_VX     0xf00

/* Balls. */
#define BALL_SCORED_FRAMES        64
#define BALL_SCORED_POPUP_AT      32 /* timer value at which the +1 popup appears */
#define BALL_SCORED_Y_OFFSET      0x12
#define BALL_SCORED_SPEED         FX32_CONST(2)
#define BALL_DRAG_MAX_X           0xf8
#define BALL_DRAG_MIN_X           8
#define BALL_DRAG_MAX_Y           0xb8
#define BALL_DRAG_MIN_Y           8
#define BALL_PULL_FAST_DELTA      10
#define BALL_MIN_PULL             0x10 /* shorter pulls drop the ball back on the launcher */
#define BALL_STRONG_PULL          0x40
#define BALL_GRAVITY_STEP         0x10
#define BALL_TUMBLE_GRAVITY_STEP  0x20
#define BALL_FRICTION_VX          0x200
#define BALL_HOP_GRAVITY          0x200
#define BALL_OFFSCREEN_TOP_Y      0x140
#define BALL_OFFSCREEN_BOTTOM_Y   0xd0
#define BALL_OFFSCREEN_RIGHT_X    0x140
#define BALL_OFFSCREEN_LEFT_X     0x40
#define BALL_GROUND_Y             0xa8
#define BALL_SPRITE_WALK_RIGHT    5
#define BALL_SPRITE_RIGHT_OFFSET  4
#define BALL_WALK_VX              FX32_CONST(1)
#define BALL_WALK_TICKS           4
#define BALL_WALK_FRAMES          4
#define BALL_WALKOFF_MAX_X        0x110
#define BALL_WALKOFF_MIN_X        16
#define BALL_INITIAL_PREV_DIST    4

/* Indices into sPachinko2CupStateTable, named after the state each row runs. */
#define CUP_INIT      0
#define CUP_WAIT      1
#define CUP_HOP_LEFT  2
#define CUP_HOP_RIGHT 3
#define CUP_DECIDE    4


/* Indices into sPachinko2PaddleStateTable, named after the state each row runs. */
#define PADDLE_SPAWN          0
#define PADDLE_DESCEND        1
#define PADDLE_SWEEP          2
#define PADDLE_BOX_LOOP       3
#define PADDLE_ORBIT          4
#define PADDLE_WEAVE          5
#define PADDLE_CROSS          6
#define PADDLE_PAUSE          7
#define PADDLE_KNOCKED_DOWN   8
#define PADDLE_FALL_TO_GROUND 9
#define PADDLE_SWING          10
#define PADDLE_RISE_HOME      11
#define PADDLE_GATHER         12
#define PADDLE_DROP_BALLS     13
#define PADDLE_FLY_AWAY       14


/* Indices into sPachinko2BallStateTable, named after the state each row runs. */
#define BALL_WAIT_GRAB 0
#define BALL_AIM       1
#define BALL_FLYING    2
#define BALL_TUMBLE    3
#define BALL_HOP       4
#define BALL_WALK_OFF  5
#define BALL_REMOVE    6
#define BALL_SCORED    7


namespace Sound {
void PlayBank2_2D(unsigned int id);
}

/* The pointer-to-member tables dispatch on this class. */
typedef void (dScMgPachinko2_c::*PMF)(int);

struct Entry {
    PMF pmf;
};

/* A random integer in [0, n): the top 15 bits of the shared generator,
   scaled. The same macro as d_s_mg_pachinko.cpp's. */
#define PACHINKO_RAND(n) (((((u32)RandomIntInternal(&gMinigameRng.value) >> 16) & 0x7fff) * (n)) >> 15)

extern "C" {

/* --- shared ov004, main and library helpers --- */
extern void Mg_RenderSpriteBoth(OamAttr *a0, int a1, int a2, int a3, int a4);
extern int Mg_RenderSpriteBothScaled(OamAttr *a, int b, int c, int d, int e, int f, int g);
extern void Mg_DrawBigNumber(int a, int b, int c, int d, int e, int f, int g);
extern int Mg_GetSubmittedScore(void);
extern int Mg_IsNewRecord(void);
extern int Mg_GetTopRecord(void);
extern void Mg_DrawTopLeftCounter(int score);
extern void Mg_DrawTopRightCounter(int, int);
extern void Mg_DrawTopCenterCounter(int a0);
extern void Mg_SubmitScore(int self);
extern void Mg_SetTopScreenYOffset(int);
extern void Mg_SetSharedState(int);
extern void FreeGfxSlotsById(int n);
extern void PlayBank2AtScreenX(int, int);
extern void *LoadFile(int handle);
extern void Deallocate(void *);
extern void DecompressLZ16(void *src, void *dst);
/* local extern: nitro/gx/gx_load.h leaves GX_LoadBG3Scr out until
 * decl_common.h's non-const spelling of it goes. */
extern void GX_LoadBG3Scr(void *, u32, u32);

/* --- ROM data this TU reads --- */
extern u8 gMainScreenLayers;
extern u8 gSubScreenLayers;
extern OamAttr *sPachinkoPipeSprites[];
/* Sprite lists: each run ends at the entry whose attr3 is 0xffff. */
OamAttr sPachinko2SparkSprite0[11] = {
    {0x00f0, 0x41e9, 0x501a, 0x0000}, {0x00f4, 0x41f4, 0x501c, 0x0000},
    {0x80f4, 0x0004, 0x501e, 0x0000}, {0x4004, 0x01f4, 0x505c, 0x0000},
    {0x0004, 0x0004, 0x505e, 0x0000}, {0x00e9, 0x41fc, 0x5018, 0x0000},
    {0x00ef, 0x4001, 0x501c, 0x0000}, {0x80ef, 0x0011, 0x501e, 0x0000},
    {0x40ff, 0x0001, 0x505c, 0x0000}, {0x00ff, 0x0011, 0x505e, 0x0000},
    {0x00ed, 0x41f2, 0x501a, 0xffff},
};
OamAttr sPachinko2SparkSprite1[9] = {
    {0x00f3, 0x41f8, 0x501a, 0x0000}, {0x00ea, 0x41e8, 0x5018, 0x0000},
    {0x00e9, 0x0001, 0x5058, 0x0000}, {0x00ed, 0x4007, 0x501a, 0x0000},
    {0x00e4, 0x61f3, 0x5018, 0x0000}, {0x00e7, 0x41f1, 0x501c, 0x0000},
    {0x80e7, 0x0001, 0x501e, 0x0000}, {0x40f7, 0x01f1, 0x505c, 0x0000},
    {0x00f7, 0x0001, 0x505e, 0xffff},
};
OamAttr sPachinko2SparkSprite2[5] = {
    {0x00ee, 0x41f9, 0x5018, 0x0000}, {0x00e6, 0x01ea, 0x5058, 0x0000},
    {0x00e1, 0x0002, 0x5078, 0x0000}, {0x00e5, 0x4009, 0x5018, 0x0000},
    {0x00e0, 0x31f6, 0x5078, 0xffff},
};
OamAttr sPachinko2SparkSprite3[5] = {
    {0x00f1, 0x01fe, 0x5058, 0x0000}, {0x00e5, 0x01eb, 0x5078, 0x0000},
    {0x00e1, 0x0004, 0x5059, 0x0000}, {0x00ea, 0x000c, 0x5078, 0x0000},
    {0x00df, 0x01f6, 0x5059, 0xffff},
};
OamAttr *sPachinko2SparkSprites[] = {sPachinko2SparkSprite0, sPachinko2SparkSprite1, sPachinko2SparkSprite2,
                                     sPachinko2SparkSprite3};
OamAttr sPachinko2PaddleOam[4] = {
    {0x0000, 0x8008, 0x1090, 0x0000},
    {0x4001, 0x91d8, 0x1090, 0x0000},
    {0x4011, 0x81d8, 0x10d0, 0x0000},
    {0x40ee, 0xc1e0, 0x3098, 0xffff},
};
OamAttr *sPachinko2PaddleSprite = sPachinko2PaddleOam;
OamAttr sPachinko2BallOam = {0x00f0, 0x81f0, 0x7158, 0xffff};
OamAttr *sPachinko2BallSprite = &sPachinko2BallOam;
OamAttr sPachinko2BallCountSprite0[3] = {
    {0x40f0, 0x81f0, 0x716c, 0x0000},
    {0x4000, 0x41f0, 0x71ac, 0x0000},
    {0x4000, 0x81f0, 0x61cc, 0xffff},
};
OamAttr sPachinko2BallCountSprite1[3] = {
    {0x40f1, 0x81f0, 0x7174, 0x0000},
    {0x4001, 0x41f0, 0x71b4, 0x0000},
    {0x4000, 0x81f0, 0x61d0, 0xffff},
};
OamAttr sPachinko2BallCountSprite2[3] = {
    {0x40f0, 0x81f0, 0x7170, 0x0000},
    {0x4000, 0x41f0, 0x71b0, 0x0000},
    {0x40fe, 0x81f0, 0x61d4, 0xffff},
};
OamAttr sPachinko2BallCountSprite3[3] = {
    {0x40f2, 0x81f0, 0x7174, 0x0000},
    {0x4002, 0x41f0, 0x71b4, 0x0000},
    {0x4000, 0x81f0, 0x61d8, 0xffff},
};
OamAttr sPachinko2BallCountSprite4[3] = {
    {0x40f0, 0x91f0, 0x716c, 0x0000},
    {0x4000, 0x51f0, 0x71ac, 0x0000},
    {0x4000, 0x91f0, 0x61cc, 0xffff},
};
OamAttr sPachinko2BallCountSprite5[3] = {
    {0x40f1, 0x91f0, 0x7174, 0x0000},
    {0x4001, 0x51f0, 0x71b4, 0x0000},
    {0x4000, 0x91f0, 0x61d0, 0xffff},
};
OamAttr sPachinko2BallCountSprite6[3] = {
    {0x40f0, 0x91f0, 0x7170, 0x0000},
    {0x4000, 0x51f0, 0x71b0, 0x0000},
    {0x40fe, 0x91f0, 0x61d4, 0xffff},
};
OamAttr sPachinko2BallCountSprite7[3] = {
    {0x40f2, 0x91f0, 0x7174, 0x0000},
    {0x4002, 0x51f0, 0x71b4, 0x0000},
    {0x4000, 0x91f0, 0x61d8, 0xffff},
};
OamAttr *sPachinko2BallCountSprites[] = {
    sPachinko2BallCountSprite0, sPachinko2BallCountSprite1, sPachinko2BallCountSprite2, sPachinko2BallCountSprite3,
    sPachinko2BallCountSprite4, sPachinko2BallCountSprite5, sPachinko2BallCountSprite6, sPachinko2BallCountSprite7,
};
extern const u8 sPachinko2CupHopRightStartFrames[4] = {6, 5, 4, 0};
extern const u8 sPachinko2CupHopLeftStartFrames[4] = {4, 5, 6, 0};
extern const unsigned char sPachinko2BallWalkOffSprites[4] = {1, 2, 3, 4};
extern const unsigned char sPachinko2PaddleCountPerLanes[8] = {2, 2, 2, 2, 2, 2, 0, 0};
extern const u8 sPachinko2CupHopLeftFrames[8] = {0, 1, 2, 3, 2, 1, 0, 0};
extern const u8 sPachinko2CupHopRightFrames[8] = {7, 8, 9, 10, 9, 8, 0, 0};
extern const unsigned char sPachinko2CupWaitFrames[8] = {11, 12, 13, 14, 15, 14, 13, 12};
extern const unsigned char sPachinko2CupWaitTimes[8] = {4, 2, 3, 2, 4, 2, 3, 2};
extern const int sPachinko2CupX[2] = {0x40, 0xc0};
extern const int sPachinko2CrossRowY[2] = {0xffffff98, 0xffffff68};
extern const int sPachinko2PaddleFlyAwayVX[3] = {0x400, 0xfffffc00, 0x0};
/* Per-cup wait-animation frame runs, read through
 * sPachinko2CupWaitFramesPerCup[cup][animStep]. */
extern const unsigned short sPachinko2CupWaitFramesCup0[8] = {16, 19, 20, 19, 20, 19, 16, 0};
extern const unsigned short sPachinko2CupWaitFramesCup1[8] = {16, 17, 18, 17, 18, 17, 16, 0};
extern const unsigned short sPachinko2CupWaitTimesAlt[8] = {5, 5, 80, 8, 80, 5, 75, 0};
extern const s32 sPachinko2CupRightStops[6] = {0x60, 0xe0, 0x58, 0xd8, 0x40, 0xc0};
extern const s32 sPachinko2CupLeftStops[6] = {0x20, 0xa0, 0x28, 0xa8, 0x40, 0xc0};
/* Per-lane paddle limits, indexed [lane][paddle]: descend stops the paddle at
 * a screen Y, sweep caps |vx|, gather is the Y it steers back to. */
extern const int sPachinko2PaddleDescendLimitsLaneConfig5[2] = {0xffffff98, 0xffffff68};
extern const int sPachinko2PaddleSweepLimitsLaneConfig5[2] = {0x00000c00, 0x00000c00};
extern const int sPachinko2PaddleSweepLimitsLaneConfig2[2] = {0x00002000, 0x00000800};
extern const int sPachinko2PaddleGatherTargetsLaneConfig3[2] = {0xffffffb0, 0xffffff70};
extern const int sPachinko2PaddleDescendLimitsLaneConfig4[2] = {0xffffff98, 0xffffff68};
extern const int sPachinko2PaddleGatherTargetsLaneConfig4[2] = {0xffffffb0, 0xffffff70};
extern const int sPachinko2PaddleGatherTargetsLaneConfig2[2] = {0xffffffb0, 0xffffff70};
extern const int sPachinko2PaddleGatherTargetsLaneConfig1[2] = {0xffffffb0, 0xffffff70};
extern const int sPachinko2PaddleGatherTargetsLaneConfig0[2] = {0xffffffb0, 0xffffff70};
extern const int sPachinko2PaddleGatherTargetsLaneConfig5[2] = {0xffffffb0, 0xffffff70};
extern const int sPachinko2PaddleSweepLimitsLaneConfig4[2] = {0x00000c00, 0x00000c00};
extern const int sPachinko2PaddleSweepLimitsLaneConfig3[2] = {0x00000c00, 0x00000c00};
extern const int sPachinko2PaddleSweepLimitsLaneConfig1[2] = {0x00000c00, 0x00000c00};
extern const int sPachinko2PaddleSweepLimitsLaneConfig0[2] = {0x00000c00, 0x00000c00};
extern const int sPachinko2PaddleDescendLimitsLaneConfig3[2] = {0xffffff80, 0xffffff80};
extern const int sPachinko2PaddleDescendLimitsLaneConfig2[2] = {0xffffffb8, 0xffffff58};
extern const int sPachinko2PaddleDescendLimitsLaneConfig1[2] = {0xffffff80, 0xffffff80};
extern const int sPachinko2PaddleDescendLimitsLaneConfig0[2] = {0xffffffb8, 0xffffff58};
const int *sPachinko2PaddleDescendLimits[6] = {
    sPachinko2PaddleDescendLimitsLaneConfig0, sPachinko2PaddleDescendLimitsLaneConfig1, sPachinko2PaddleDescendLimitsLaneConfig2,
    sPachinko2PaddleDescendLimitsLaneConfig3, sPachinko2PaddleDescendLimitsLaneConfig4, sPachinko2PaddleDescendLimitsLaneConfig5,
};
const int *sPachinko2PaddleSweepLimits[6] = {
    sPachinko2PaddleSweepLimitsLaneConfig0, sPachinko2PaddleSweepLimitsLaneConfig1, sPachinko2PaddleSweepLimitsLaneConfig2,
    sPachinko2PaddleSweepLimitsLaneConfig3, sPachinko2PaddleSweepLimitsLaneConfig4, sPachinko2PaddleSweepLimitsLaneConfig5,
};
const unsigned short *sPachinko2CupWaitFramesPerCup[2] = {
    sPachinko2CupWaitFramesCup0,
    sPachinko2CupWaitFramesCup1,
};
/* Per-lane paddle gather Y rows, indexed by mLaneConfig. */
const int *sPachinko2PaddleGatherTargets[6] = {
    sPachinko2PaddleGatherTargetsLaneConfig0, sPachinko2PaddleGatherTargetsLaneConfig1, sPachinko2PaddleGatherTargetsLaneConfig2,
    sPachinko2PaddleGatherTargetsLaneConfig3, sPachinko2PaddleGatherTargetsLaneConfig4, sPachinko2PaddleGatherTargetsLaneConfig5,
};

/* The three pointer-to-member tables the helpers dispatch through. */
extern Entry sPachinko2CupStateTable[];
extern Entry sPachinko2BallStateTable[];
extern PMF sPachinko2PaddleStateTable[];

} /* extern "C" */
extern int Sound_PlayIfNotActive(int a, int b, int c, short d);
extern int ScreenXToPan(int a);
extern int Sound_KeepLoopingWithTrackParams(int a, int b, int c, int d, int e, int f, int g, short h);

/* Both variants come from this one definition: D1 stores this class's
   vtable and calls dScMgBase_c's D2; D0 adds dScMgBase_c::operator delete. */
dScMgPachinko2_c::~dScMgPachinko2_c() {}

void dScMgPachinko2_c::CupSlot_DrawAll() {
    int i;
    for (i = 0; i < PACHINKO2_NUM_CUPS; i++) {
        if (mCups[i].visible) {
            Mg_RenderSpriteBoth(sPachinkoPipeSprites[mCups[i].frame], mCups[i].x >> 12,
                                mCups[i].y >> 12, -1, 2); /* OAM priority 2 */
        }
    }
}

/* Arm both cups and reset their movement history. */
void dScMgPachinko2_c::CupSlot_ResetAll() {
    int i;

    for (i = 0; i < PACHINKO2_NUM_CUPS; i++) {
        mCups[i].armed = 1;
        mCups[i].lastMove = CUP_NO_LAST_MOVE;
        mCups[i].hops = 0;
        mCups[i].repeats = 0;
    }
}

void dScMgPachinko2_c::Cup_PickTarget(int k) {
    int found = 0;
    int i;
    for (i = 0; i < PACHINKO2_NUM_BALLS; i++) {
        int dx, dy;
        if (mBalls[i].active == 0)
            continue;
        if (mBalls[i].state < BALL_TUMBLE)
            continue;
        dx = (mBalls[i].x - mCups[k].x) >> 12;
        dy = (mBalls[i].y - mCups[k].y) >> 12;
        if (dx < -CUP_SENSE_HALF_WIDTH)
            continue;
        if (dx > CUP_SENSE_HALF_WIDTH)
            continue;
        if (dy < 0)
            continue;
        if (dy <= CUP_SENSE_DEPTH) {
            found++;
            break;
        }
    }
    if (found == 0)
        return;
    if (PACHINKO_COIN_FLIP()) {
        mCups[k].state = CUP_HOP_RIGHT;
        mCups[k].phase = 0;
        mCups[k].vx = CUP_HOP_START_VX;
        mCups[k].frame = CUP_IDLE_FRAME;
        mCups[k].animStep = 0;
        mCups[k].timer = 0;
        mCups[k].dir = 1;
    } else {
        mCups[k].state = CUP_HOP_LEFT;
        mCups[k].phase = 0;
        mCups[k].vx = -CUP_HOP_START_VX;
        mCups[k].frame = CUP_IDLE_FRAME;
        mCups[k].animStep = 0;
        mCups[k].timer = 0;
        mCups[k].dir = 0;
    }
}

void dScMgPachinko2_c::Cup_StateDecide(int n) {
    int moveSideways;
    moveSideways = 0;
    if (PACHINKO_COIN_FLIP()) {
        moveSideways = 1;
        if (PACHINKO_RAND(CUP_LEFT_ONE_IN)) {
            mCups[n].state = CUP_HOP_RIGHT;
            mCups[n].vx = CUP_HOP_START_VX;
        } else {
            mCups[n].state = CUP_HOP_LEFT;
            mCups[n].vx = -CUP_HOP_START_VX;
        }
        mCups[n].hops = PACHINKO_RAND(CUP_MAX_HOPS) + 1;
    } else {
        mCups[n].state = CUP_WAIT;
        mCups[n].hops = PACHINKO_COIN_FLIP();
    }

    {
        unsigned int lastMove = mCups[n].lastMove;
        if (lastMove != CUP_NO_LAST_MOVE) {
            if (moveSideways == lastMove) {
                mCups[n].repeats += 1;
                if (mCups[n].repeats >= CUP_MAX_REPEATS) {
                    if (moveSideways != 0) {
                        mCups[n].state = CUP_WAIT;
                        mCups[n].hops = PACHINKO_COIN_FLIP();
                        moveSideways = 0;
                    } else {
                        if (PACHINKO_COIN_FLIP()) {
                            mCups[n].state = CUP_HOP_RIGHT;
                            mCups[n].vx = CUP_HOP_START_VX;
                        } else {
                            mCups[n].state = CUP_HOP_LEFT;
                            mCups[n].vx = -CUP_HOP_START_VX;
                        }
                        mCups[n].hops = PACHINKO_RAND(CUP_MAX_HOPS) + 1;
                        moveSideways = 1;
                    }
                }
            } else {
                mCups[n].repeats = 0;
            }
        }
    }

    mCups[n].lastMove = moveSideways;
    mCups[n].phase = 0;
    mCups[n].frame = CUP_IDLE_FRAME;
    mCups[n].animStep = 0;
    mCups[n].timer = 0;
    mCups[n].dir = 1;
}

void dScMgPachinko2_c::Cup_StateHopRight(int i) {
    int screenX;

    if (mCups[i].phase == 1) {
        mCups[i].timer++;
        if (mCups[i].timer < CUP_ANIM_TICKS)
            return;
        mCups[i].timer = 0;
        mCups[i].animStep++;
        if (mCups[i].animStep >= CUP_LAND_STEPS) {
            mCups[i].animStep = 0;
            mCups[i].state = CUP_HOP_LEFT;
            if (mCups[i].armed != 0) {
                if (mCups[i].hops != 0) {
                    mCups[i].phase = 0;
                    mCups[i].hops--;
                    return;
                }
            }
            mCups[i].phase = CUP_PHASE_SETTLE;
            return;
        }
        mCups[i].frame = sPachinko2CupHopRightStartFrames[mCups[i].animStep];
        return;
    }

    mCups[i].timer++;
    if (mCups[i].timer >= CUP_ANIM_TICKS) {
        mCups[i].timer = 0;
        mCups[i].animStep++;
        if (mCups[i].animStep >= CUP_HOP_ANIM_STEPS)
            mCups[i].animStep = 0;
        mCups[i].frame = sPachinko2CupHopRightFrames[mCups[i].animStep];
    }

    mCups[i].x = mCups[i].x + mCups[i].vx;
    screenX = mCups[i].x >> 0xc;

    if (mCups[i].phase == CUP_PHASE_SETTLE) {
        if (screenX >= sPachinko2CupRightStops[i + CUP_STOPS_REST]) {
            mCups[i].x = sPachinko2CupRightStops[i + CUP_STOPS_REST] << 0xc;
            mCups[i].vx = 0;
            mCups[i].phase = 0;
            mCups[i].state = CUP_INIT;
            return;
        }
    }

    if (screenX >= sPachinko2CupRightStops[i + CUP_STOPS_SLOW]) {
        if (mCups[i].vx >= CUP_HOP_MIN_VX) {
            mCups[i].vx = mCups[i].vx - CUP_HOP_ACCEL;
        }
    } else {
        mCups[i].vx = mCups[i].vx + CUP_HOP_ACCEL;
    }

    if (screenX < sPachinko2CupRightStops[i])
        return;

    mCups[i].x = sPachinko2CupRightStops[i] << 0xc;
    mCups[i].vx = -CUP_BOUNCE_VX;
    mCups[i].phase++;
    mCups[i].timer = 0;
    mCups[i].animStep = 0;
    mCups[i].frame = sPachinko2CupHopRightStartFrames[0];
}

void dScMgPachinko2_c::Cup_StateHopLeft(int i) {
    int screenX;

    if (mCups[i].phase == 1) {
        mCups[i].timer++;
        if (mCups[i].timer < CUP_ANIM_TICKS)
            return;
        mCups[i].timer = 0;
        mCups[i].animStep++;
        if (mCups[i].animStep >= CUP_LAND_STEPS) {
            mCups[i].animStep = 0;
            mCups[i].state = CUP_HOP_RIGHT;
            if (mCups[i].armed != 0) {
                if (mCups[i].hops != 0) {
                    mCups[i].phase = 0;
                    mCups[i].hops--;
                    return;
                }
            }
            mCups[i].phase = CUP_PHASE_SETTLE;
            return;
        }
        mCups[i].frame = sPachinko2CupHopLeftStartFrames[mCups[i].animStep];
        return;
    }

    mCups[i].timer++;
    if (mCups[i].timer >= CUP_ANIM_TICKS) {
        mCups[i].timer = 0;
        mCups[i].animStep++;
        if (mCups[i].animStep >= CUP_HOP_ANIM_STEPS)
            mCups[i].animStep = 0;
        mCups[i].frame = sPachinko2CupHopLeftFrames[mCups[i].animStep];
    }

    mCups[i].x = mCups[i].x + mCups[i].vx;
    screenX = mCups[i].x >> 0xc;

    if (mCups[i].phase == CUP_PHASE_SETTLE) {
        if (screenX <= sPachinko2CupLeftStops[i + CUP_STOPS_REST]) {
            mCups[i].x = sPachinko2CupLeftStops[i + CUP_STOPS_REST] << 0xc;
            mCups[i].vx = 0;
            mCups[i].phase = 0;
            mCups[i].state = CUP_INIT;
            return;
        }
    }

    if (screenX <= sPachinko2CupLeftStops[i + CUP_STOPS_SLOW]) {
        if (mCups[i].vx <= -CUP_HOP_MIN_VX) {
            mCups[i].vx = mCups[i].vx + CUP_HOP_ACCEL;
        }
    } else {
        mCups[i].vx = mCups[i].vx - CUP_HOP_ACCEL;
    }

    if (screenX > sPachinko2CupLeftStops[i])
        return;

    mCups[i].x = sPachinko2CupLeftStops[i] << 0xc;
    mCups[i].vx = CUP_BOUNCE_VX;
    mCups[i].phase++;
    mCups[i].timer = 0;
    mCups[i].animStep = 0;
    mCups[i].frame = sPachinko2CupHopLeftStartFrames[0];
}

void dScMgPachinko2_c::Cup_StateWait(int k) {
    if (mCups[k].armed != 0) {
        mCups[k].timer++;
        if (mCups[k].timer >= sPachinko2CupWaitTimes[mCups[k].animStep]) {
            mCups[k].timer = 0;
            mCups[k].animStep++;
            if (mCups[k].animStep >= CUP_WAIT_STEPS) {
                mCups[k].animStep = 0;
                if (mCups[k].hops == 0) {
                    mCups[k].state = CUP_DECIDE;
                    mCups[k].frame = CUP_IDLE_FRAME;
                    return;
                }
                mCups[k].hops--;
            }
        }
        mCups[k].frame = sPachinko2CupWaitFrames[mCups[k].animStep];
    } else {
        mCups[k].timer++;
        if (mCups[k].timer >= sPachinko2CupWaitTimesAlt[mCups[k].animStep]) {
            mCups[k].timer = 0;
            mCups[k].animStep++;
            if (mCups[k].animStep >= CUP_WAIT_ALT_STEPS) {
                mCups[k].animStep = 0;
            }
            mCups[k].frame = sPachinko2CupWaitFramesPerCup[k][mCups[k].animStep];
        }
        Cup_PickTarget(k);
    }
}

void dScMgPachinko2_c::Cup_StateInit(int i) {
    mCups[i].frame = CUP_IDLE_FRAME;
    mCups[i].animStep = 0;
    mCups[i].timer = 0;
    mCups[i].visible = 1;
    mCups[i].state = CUP_WAIT;
}

void dScMgPachinko2_c::Cup_DrawAll() {
    for (int i = 0; i < PACHINKO2_NUM_CUPS; i++) {
        if (mCups[i].active != 0)
            (this->*sPachinko2CupStateTable[mCups[i].state].pmf)(i);
    }
}

void dScMgPachinko2_c::Cup_ShowAll() {
    int i;
    for (i = 0; i < PACHINKO2_NUM_CUPS; i++) {
        mCups[i].active = 1;
        mCups[i].visible = 0;
        mCups[i].state = CUP_INIT;
        mCups[i].phase = 0;
        mCups[i].frame = 0;
        mCups[i].animStep = 0;
        mCups[i].dir = 0;
        mCups[i].x = sPachinko2CupX[i] << 12;
        mCups[i].y = FX32_CONST(104);
    }
}

void dScMgPachinko2_c::Cup_HideAll() {
    for (int i = 0; i < PACHINKO2_NUM_CUPS; i++) {
        mCups[i].active = 0;
        mCups[i].visible = 0;
        mCups[i].armed = 0;
    }
}

void dScMgPachinko2_c::ChooseLaneConfig() {
    s32 nextConfig;
    unsigned int configOffset;
    if (mLevel != 0) {
        nextConfig = PACHINKO_RAND(PACHINKO2_NUM_LANE_CONFIGS);
        if (mLaneConfig == nextConfig) {
            configOffset = PACHINKO_RAND(PACHINKO2_NUM_LANE_CONFIGS - 1) + 1;
            nextConfig = nextConfig + configOffset;
            if (nextConfig >= PACHINKO2_NUM_LANE_CONFIGS)
                nextConfig -= PACHINKO2_NUM_LANE_CONFIGS;
        }
        mLaneConfig = nextConfig;
        return;
    }
    mLaneConfig = PACHINKO_RAND(PACHINKO2_NUM_LANE_CONFIGS);
}

void dScMgPachinko2_c::Popup_DrawAll() {
    for (int i = 0; i < PACHINKO2_NUM_POPUPS; i++) {
        if (mScorePops[i].visible != 0) {
            Mg_DrawBigNumber(mScorePops[i].x >> 12, mScorePops[i].y >> 12, mScorePops[i].score, -1,
                             -1, 0, 0);
        }
    }
}

void dScMgPachinko2_c::Popup_UpdateAll() {
    for (int i = 0; i < PACHINKO2_NUM_POPUPS; i++) {
        if (mScorePops[i].active != 0) {
            if (mScorePops[i].settled == 0) {
                mScorePops[i].y += mScorePops[i].vy;
                mScorePops[i].vy -= POPUP_GRAVITY;
                if (mScorePops[i].life == POPUP_SETTLE_LIFE)
                    mScorePops[i].settled += 1;
            }
            if (mScorePops[i].life != 0) {
                mScorePops[i].life -= 1;
            } else {
                mScorePops[i].visible = 0;
                mScorePops[i].active = 0;
                mScorePops[i].life = 0;
            }
        }
    }
}

void dScMgPachinko2_c::Popup_Spawn(int ballX, int ballY, int value) {
    for (int i = 0; i < PACHINKO2_NUM_POPUPS; i++) {
        if (mScorePops[i].active == 0) {
            mScorePops[i].active = 1;
            mScorePops[i].visible = 1;
            if (ballX >= FX32_CONST(PACHINKO2_CENTER_X))
                mScorePops[i].x = FX32_CONST(164);
            else
                mScorePops[i].x = FX32_CONST(92);
            mScorePops[i].y = ballY + FX32_CONST(POPUP_Y_OFFSET);
            mScorePops[i].unusedWord = 0;
            mScorePops[i].vy = 0;
            mScorePops[i].score = value;
            mScorePops[i].settled = 0;
            mScorePops[i].life = POPUP_LIFE_FRAMES;
            return;
        }
    }
}

void dScMgPachinko2_c::Spark_DrawAll() {
    for (int i = 0; i < PACHINKO2_NUM_SPARKS; i++) {
        if (mHitFx[i].visible != 0) {
            Mg_RenderSpriteBoth(sPachinko2SparkSprites[mHitFx[i].frame], mHitFx[i].x >> 12,
                                mHitFx[i].y >> 12, -1, -1);
        }
    }
}

/* Hold the first frame until timer reaches eight, then advance each
 * update. The timer is not reset between frames. */
void dScMgPachinko2_c::Spark_UpdateAll() {
    for (int i = 0; i < PACHINKO2_NUM_SPARKS; i++) {
        if (mHitFx[i].active == 0)
            continue;
        mHitFx[i].timer++;
        if (mHitFx[i].timer < SPARK_HOLD_TICKS)
            continue;
        mHitFx[i].frame++;
        if (mHitFx[i].frame >= SPARK_NUM_FRAMES) {
            mHitFx[i].active = 0;
            mHitFx[i].frame = 0;
            mHitFx[i].visible = 0;
        }
    }
}

void dScMgPachinko2_c::Spark_Spawn(int x, int y) {
    int i = 0;
    do {
        if (mHitFx[i].active == 0) {
            mHitFx[i].x = x;
            mHitFx[i].y = y;
            mHitFx[i].active = 1;
            mHitFx[i].timer = 0;
            mHitFx[i].vx = 0;
            mHitFx[i].vy = 0;
            mHitFx[i].visible = 1;
            mHitFx[i].frame = 0;
            return;
        }
        i++;
    } while (i < PACHINKO2_NUM_SPARKS);
}

void dScMgPachinko2_c::DrawScore() {
    if (mPhase < PACHINKO2_TIME_UP)
        return;
    Mg_DrawTopRightCounter(Mg_GetSubmittedScore(), 6 /* digits */);
}

void dScMgPachinko2_c::DrawTopRecord() {
    if (mPhase < PACHINKO2_TIME_UP)
        return;
    Mg_DrawTopLeftCounter(Mg_GetTopRecord());
}

void dScMgPachinko2_c::StartRoundEnd(int a) {
    char *dst;
    /* volatile: the ROM spills the fill value to the stack and reloads it;
       a literal 0 or a plain local is 8 bytes shorter (known unsolved). */
    volatile unsigned short v;
    mPhase = PACHINKO2_RESULTS;
    mEndTimer = PACHINKO2_END_DELAY;
    dst = (char *)G2S_GetBG2CharPtr();
    v = 0;
    MI_CpuFill16(dst, v, PACHINKO2_BG2_BYTES);
    mResult = a;
    Ball_ClearAll();
}

void dScMgPachinko2_c::CheckRoundOver() {
    int count;
    int i;

    if (mPaddles[0].ballsHeld && mPaddles[0].active)
        return;
    if (mPaddles[1].ballsHeld && mPaddles[1].active)
        return;
    if (mPaddles[2].ballsHeld && mPaddles[2].active)
        return;
    if (mPaddles[0].state != PADDLE_DROP_BALLS && mPaddles[0].active)
        return;
    if (mPaddles[1].state != PADDLE_DROP_BALLS && mPaddles[1].active)
        return;
    if (mPaddles[2].state != PADDLE_DROP_BALLS && mPaddles[2].active)
        return;

    count = 0;
    for (i = 0; i < PACHINKO2_NUM_BALLS; i++) {
        if (mBalls[i].active) {
            count++;
            break;
        }
    }
    if (count)
        return;

    if (Mg_IsNewRecord())
        StartRoundEnd(1);
    else
        StartRoundEnd(0);
    Paddle_HideAll();
}

void dScMgPachinko2_c::Paddle_DrawAll() {
    int i;
    for (i = 0; i < PACHINKO2_NUM_PADDLES; i++) {
        if (mPaddles[i].visible) {
            Mg_RenderSpriteBoth(sPachinko2PaddleSprite, mPaddles[i].x >> 12, mPaddles[i].y >> 12,
                                -1, -1);
        }
    }
}

void dScMgPachinko2_c::Paddle_HideAll() {
    for (int i = 0; i < PACHINKO2_NUM_PADDLES; i++) {
        if (mPaddles[i].active != 0) {
            mPaddles[i].state = PADDLE_FLY_AWAY;
            mPaddles[i].timer = PADDLE_FLY_AWAY_DELAY;
        }
    }
}

void dScMgPachinko2_c::Paddle_Stop(int idx) {
    if (mPaddles[idx].active == 0)
        return;
    mPaddles[idx].angle = 0;
    mPaddles[idx].speed = 0;
    mPaddles[idx].timer = PADDLE_GATHER_DELAY;
    mPaddles[idx].state = PADDLE_GATHER;
}

void dScMgPachinko2_c::Paddle_CheckBallHits(int idx) {
    if (mPaddles[idx].state == PADDLE_SPAWN)
        return;
    if (mPaddles[idx].state >= PADDLE_GATHER)
        return;

    for (int i = 0; i < PACHINKO2_NUM_BALLS; i++) {
        if (mBalls[i].active != 0) {
            if (mBalls[i].state >= BALL_FLYING) {
                if (mBalls[i].vy > FX32_CONST(2)) {
                    int dx = (mPaddles[idx].x - mBalls[i].x) >> 12;
                    int dy = (mPaddles[idx].y - mBalls[i].y) >> 12;
                    if (dx >= -PADDLE_HIT_HALF_WIDTH && dx <= PADDLE_HIT_HALF_WIDTH && dy >= 0 && dy <= PADDLE_HIT_DEPTH) {
                        /* Catch the center; the next two bands bounce the ball. */
                        if (dx >= -PADDLE_CATCH_HALF_WIDTH && dx <= PADDLE_CATCH_HALF_WIDTH) {
                            mPaddles[idx].ballsHeld++;
                            mBalls[i].visible = 0;
                            mBalls[i].active = 0;
                            Spark_Spawn(mBalls[i].x, mBalls[i].y);
                            PlayBank2AtScreenX(NCS_SE_MGM_BALL_IN, mBalls[i].x);
                            Paddle_Hit(idx);
                        } else if (dx >= -PADDLE_BOUNCE_HALF_WIDTH && dx <= PADDLE_BOUNCE_HALF_WIDTH) {
                            if (dx < 0)
                                mBalls[i].vx = mPaddles[idx].vx - PADDLE_BOUNCE_VX;
                            else
                                mBalls[i].vx = mPaddles[idx].vx + PADDLE_BOUNCE_VX;
                            mBalls[i].vy = -FX32_CONST(2);
                            Sound::PlayBank2_2D(NCS_SE_MGM_BALL_FLICK);
                        } else {
                            if (dx < 0)
                                mBalls[i].vx = PADDLE_BOUNCE_VX;
                            else
                                mBalls[i].vx = -PADDLE_BOUNCE_VX;
                            mBalls[i].vy = -FX32_CONST(2.5);
                            Sound::PlayBank2_2D(NCS_SE_MGM_BALL_FLICK);
                        }
                    }
                }
            }
        }
    }
}

void dScMgPachinko2_c::Paddle_StateFlyAway(int i) {
    int screenY;
    u8 dir;

    if (mPaddles[i].timer != 0) {
        mPaddles[i].timer--;
        if ((short)mPaddles[i].timer > 0)
            return;
        mPaddles[i].vy = 0;
        mPaddles[i].vx = sPachinko2PaddleFlyAwayVX[i];
        mPaddles[i].dir = i;
        return;
    }

    mPaddles[i].x += mPaddles[i].vx;
    mPaddles[i].y += mPaddles[i].vy;
    mPaddles[i].vy -= PADDLE_FLY_GRAVITY;
    dir = mPaddles[i].dir;
    if (dir == 0) {
        if (mPaddles[i].vx <= PADDLE_SPEED_CAP)
            mPaddles[i].vx += PADDLE_FLY_ACCEL;
    } else if (dir == 1) {
        if (mPaddles[i].vx >= -PADDLE_SPEED_CAP)
            mPaddles[i].vx -= PADDLE_FLY_ACCEL;
    }

    screenY = mPaddles[i].y >> 12;
    if (screenY <= -PADDLE_OFFSCREEN_Y) {
        mPaddles[i].active = 0;
        mPaddles[i].visible = 0;
    }
}

void dScMgPachinko2_c::Paddle_StateDropBalls(int idx) {

    if (mPaddles[idx].timer != 0) {
        mPaddles[idx].timer -= 1;
        if ((short)mPaddles[idx].timer < 0) {
            mPaddles[idx].timer = 0;
        }
        return;
    }
    if (mPaddles[idx].ballsHeld != 0) {
        int x;
        int z;

        mPaddles[idx].ballsHeld -= 1;
        mPaddles[idx].timer = PADDLE_DROP_INTERVAL;
        x = mPaddles[idx].x >> 12;
        z = mPaddles[idx].y >> 12;
        Ball_HitAt(x, z, mPaddles[idx].ballsHeld & 1);
    }
}

void dScMgPachinko2_c::Paddle_StateGather(int i) {
    if (mPaddles[i].timer != 0) {
        mPaddles[i].timer--;
        if ((s16)mPaddles[i].timer < 0)
            mPaddles[i].timer = 0;
        return;
    }

    {
        int targetY = sPachinko2PaddleGatherTargets[mLaneConfig][i];
        int deltaX = PACHINKO2_CENTER_X - (mPaddles[i].x >> 12);
        int currentY = mPaddles[i].y;

        /* Kept: the self-select orders the rsb for deltaX before the y
           subtract. Six plain spellings (no temporaries, deltaY first or
           last, x/y temporaries) all swap those two words. Kept (#821 r97):
           eight declaration orders (targetY last, currentY first, a y >> 12
           or deltaY local, none) are 2 words off as well. */
        currentY = deltaX ? currentY : currentY;
        mPaddles[i].angle = cstd::atan2(targetY - (currentY >> 12), deltaX);

        {
            fx16 c = FX_CosIdx(mPaddles[i].angle >> 4);
            mPaddles[i].x += FX_MUL(c, mPaddles[i].speed);
        }
        {
            fx16 s = FX_SinIdx(mPaddles[i].angle >> 4);
            mPaddles[i].y += FX_MUL(s, mPaddles[i].speed);
        }

        mPaddles[i].speed += FX32_CONST(0.0625);

        {
            int dx = (mPaddles[i].x >> 12) - PACHINKO2_CENTER_X;
            int dy = (mPaddles[i].y >> 12) - targetY;
            if (dx < -PADDLE_GATHER_TOLERANCE)
                return;
            if (dx > PADDLE_GATHER_TOLERANCE)
                return;
            if (dy < -PADDLE_GATHER_TOLERANCE)
                return;
            if (dy > PADDLE_GATHER_TOLERANCE)
                return;
        }

        mPaddles[i].x = FX32_CONST(128);
        mPaddles[i].y = targetY << 12;
        mPaddles[i].state = PADDLE_DROP_BALLS;
        CupSlot_ResetAll();
        mPaddles[i].timer = PADDLE_FIRST_DROP_DELAY;
        if (i & 1) {
            mPaddles[i].timer += PADDLE_ODD_DROP_EXTRA;
        }
    }
}

void dScMgPachinko2_c::Paddle_StateRiseHome(int idx) {
    if (mPaddles[idx].timer != 0) {
        mPaddles[idx].timer -= 1;
        return;
    }
    mPaddles[idx].y += mPaddles[idx].vy;
    mPaddles[idx].vy -= PADDLE_RISE_DECEL;
    int homeY = mPaddles[idx].homeY;
    int y = mPaddles[idx].y;
    if (homeY < y)
        return;
    mPaddles[idx].y = homeY;
    mPaddles[idx].state = mPaddles[idx].savedState;
    mPaddles[idx].vx = mPaddles[idx].savedVx;
    mPaddles[idx].vy = mPaddles[idx].savedVy;
}

void dScMgPachinko2_c::Paddle_StateSwing(int idx) {
    mPaddles[idx].x += mPaddles[idx].vx;

    if (mPaddles[idx].swing == 0) {
        mPaddles[idx].vx += PADDLE_SWING_ACCEL;
        if (mPaddles[idx].vx >= PADDLE_SWING_VX_LIMIT) {
            mPaddles[idx].swing = 1;
        }
    } else if (mPaddles[idx].swing == 1) {
        mPaddles[idx].vx -= PADDLE_SWING_ACCEL;
        if (mPaddles[idx].vx <= -PADDLE_SWING_VX_LIMIT) {
            mPaddles[idx].swing = 0;
        }
    }

    if (mPaddles[idx].timer != 0) {
        mPaddles[idx].timer--;
        return;
    }

    if ((mPaddles[idx].x - mPaddles[idx].homeX) >> 12 < -PADDLE_HOME_TOLERANCE) {
        return;
    }
    if ((mPaddles[idx].x - mPaddles[idx].homeX) >> 12 > PADDLE_HOME_TOLERANCE) {
        return;
    }

    mPaddles[idx].timer = PADDLE_RISE_DELAY;
    mPaddles[idx].vy = 0;
    mPaddles[idx].state = PADDLE_RISE_HOME;
    mPaddles[idx].x = mPaddles[idx].homeX;
    mPaddles[idx].vx = 0;
}

void dScMgPachinko2_c::Paddle_StateFallToGround(int i) {
    int screenY;
    mPaddles[i].y += mPaddles[i].vy;
    screenY = mPaddles[i].y >> 12;
    if (mPaddles[i].vy <= FX32_CONST(4))
        mPaddles[i].vy += PADDLE_FALL_GRAVITY;
    if (screenY < PADDLE_GROUND_Y)
        return;
    mPaddles[i].y = FX32_CONST(160);
    mPaddles[i].state = PADDLE_SWING;
    mPaddles[i].vy = 0;
    mPaddles[i].timer = PADDLE_SWING_DELAY;
    if (PACHINKO_COIN_FLIP()) {
        mPaddles[i].vx = PADDLE_SWING_START_VX;
        mPaddles[i].swing = 0;
    } else {
        mPaddles[i].vx = -PADDLE_SWING_START_VX;
        mPaddles[i].swing = 1;
    }
}

void dScMgPachinko2_c::Paddle_StateKnockedDown(int i) {
    int distanceBelowHome;
    mPaddles[i].y += mPaddles[i].vy;
    distanceBelowHome = (mPaddles[i].y - mPaddles[i].homeY) >> 12;
    if (distanceBelowHome >= PADDLE_KNOCK_SLOW_DEPTH) {
        if (mPaddles[i].vy >= PADDLE_KNOCK_SLOW_VY)
            mPaddles[i].vy -= PADDLE_RISE_DECEL;
    } else if (mPaddles[i].vy <= FX32_CONST(4)) {
        mPaddles[i].vy += PADDLE_FALL_GRAVITY;
    }
    if (distanceBelowHome < PADDLE_KNOCK_DEPTH)
        return;
    mPaddles[i].timer = PADDLE_RISE_DELAY;
    mPaddles[i].vy = 0;
    mPaddles[i].state = PADDLE_RISE_HOME;
}

void dScMgPachinko2_c::Paddle_Hit(int i) {
    if ((int)mPaddles[i].state >= PADDLE_KNOCKED_DOWN)
        return;

    mPaddles[i].hits += 1;

    if (mPaddles[i].hits < PADDLE_HITS_TO_KNOCK_DOWN)
        return;

    mPaddles[i].homeX = mPaddles[i].x;
    mPaddles[i].homeY = mPaddles[i].y;
    mPaddles[i].savedState = mPaddles[i].state;
    mPaddles[i].savedVx = mPaddles[i].vx;
    mPaddles[i].savedVy = mPaddles[i].vy;
    mPaddles[i].vx = 0;
    mPaddles[i].vx = 0; /* stored twice in the ROM too */
    mPaddles[i].vy = FX32_CONST(2);

    if (mPaddles[i].flip != 0)
        mPaddles[i].state = PADDLE_FALL_TO_GROUND;
    else
        mPaddles[i].state = PADDLE_KNOCKED_DOWN;

    mPaddles[i].hits = 0;

    mPaddles[i].flip ^= 1;
}

void dScMgPachinko2_c::Paddle_StatePause(int i) {
    mPaddles[i].sound = Sound_PlayIfNotActive(mPaddles[i].sound, NCS_SEQARC_SYSTEM, NCS_SE_MGM_JUGEM_FLOAT, 0);

    if (mPaddles[i].timer != 0) {
        mPaddles[i].timer -= 1;
        if ((short)mPaddles[i].timer < 0)
            mPaddles[i].timer = 0;
        return;
    }

    if (mLaneConfig == PACHINKO2_LANES_BOX)
        mPaddles[i].state = PADDLE_BOX_LOOP;
    else
        mPaddles[i].state = PADDLE_SWEEP;
}

void dScMgPachinko2_c::Paddle_StateCross(int i) {
    int screenX;
    int screenY;
    u8 step;

    if (mPaddles[i].timer != 0) {
        mPaddles[i].timer--;
        return;
    }

    mPaddles[i].x += mPaddles[i].vx;
    mPaddles[i].y += mPaddles[i].vy;
    screenX = mPaddles[i].x >> 12;
    step = mPaddles[i].step;
    screenY = mPaddles[i].y >> 12;

    if (step == 0) {
        if (screenX >= PADDLE_RIGHT_TURN_X) {
            mPaddles[i].timer = PADDLE_TURN_DELAY;
            mPaddles[i].step++;
            mPaddles[i].vx = 0;
            mPaddles[i].vy = 0;
            return;
        }
        if (screenX >= PACHINKO2_CENTER_X) {
            if (mPaddles[i].vx >= PADDLE_BRAKE_FLOOR)
                mPaddles[i].vx -= PADDLE_BRAKE;
            if (i == 0) {
                if (mPaddles[i].vy <= PADDLE_SPEED_CAP)
                    mPaddles[i].vy += PADDLE_CROSS_VACCEL;
            } else {
                if (mPaddles[i].vy >= -PADDLE_SPEED_CAP)
                    mPaddles[i].vy -= PADDLE_CROSS_VACCEL;
            }
        } else {
            if (mPaddles[i].vx <= PADDLE_SPEED_CAP)
                mPaddles[i].vx += PADDLE_CROSS_HACCEL;
            if (i == 0) {
                if (screenY != sPachinko2CrossRowY[i]) {
                    if (mPaddles[i].vy >= -PADDLE_SPEED_CAP)
                        mPaddles[i].vy -= PADDLE_CROSS_VRETURN;
                } else {
                    mPaddles[i].vy = 0;
                }
            } else {
                if (screenY != sPachinko2CrossRowY[i]) {
                    if (mPaddles[i].vy <= PADDLE_SPEED_CAP)
                        mPaddles[i].vy += PADDLE_CROSS_VRETURN;
                } else {
                    mPaddles[i].vy = 0;
                }
            }
        }
    } else if (step == 1) {
        if (screenX <= PADDLE_LEFT_TURN_X) {
            mPaddles[i].timer = PADDLE_TURN_DELAY;
            mPaddles[i].step = 0;
            mPaddles[i].vx = 0;
            mPaddles[i].vy = 0;
            return;
        }
        if (screenX <= PACHINKO2_CENTER_X) {
            if (mPaddles[i].vx <= -PADDLE_BRAKE_FLOOR)
                mPaddles[i].vx += PADDLE_BRAKE;
            if (i == 0) {
                if (mPaddles[i].vy <= PADDLE_SPEED_CAP)
                    mPaddles[i].vy += PADDLE_CROSS_VACCEL;
            } else {
                if (mPaddles[i].vy >= -PADDLE_SPEED_CAP)
                    mPaddles[i].vy -= PADDLE_CROSS_VACCEL;
            }
        } else {
            if (mPaddles[i].vx >= -PADDLE_SPEED_CAP)
                mPaddles[i].vx -= PADDLE_CROSS_HACCEL;
            if (i == 0) {
                if (screenY != sPachinko2CrossRowY[i]) {
                    if (mPaddles[i].vy >= -PADDLE_SPEED_CAP)
                        mPaddles[i].vy -= PADDLE_CROSS_VRETURN;
                } else {
                    mPaddles[i].vy = 0;
                }
            } else {
                if (screenY != sPachinko2CrossRowY[i]) {
                    if (mPaddles[i].vy <= PADDLE_SPEED_CAP)
                        mPaddles[i].vy += PADDLE_CROSS_VRETURN;
                } else {
                    mPaddles[i].vy = 0;
                }
            }
        }
    }

    mPaddles[i].sound = Sound_PlayIfNotActive(mPaddles[i].sound, NCS_SEQARC_SYSTEM, NCS_SE_MGM_JUGEM_FLOAT, 0);
}

void dScMgPachinko2_c::Paddle_StateWeave(int i) {
    int screenX;
    u8 dir;

    if (mPaddles[i].timer != 0) {
        mPaddles[i].timer -= 1;
        return;
    }

    mPaddles[i].x += mPaddles[i].vx;
    mPaddles[i].y += mPaddles[i].vy;
    dir = mPaddles[i].dir;
    screenX = mPaddles[i].x >> 12;

    if (dir != 0) {
        if (screenX >= PACHINKO2_CENTER_X) {
            if (mPaddles[i].vx >= PADDLE_BRAKE_FLOOR)
                mPaddles[i].vx -= PADDLE_BRAKE;
        } else {
            if (mPaddles[i].vx <= PADDLE_LOOP_SPEED_CAP)
                mPaddles[i].vx += PADDLE_LOOP_ACCEL;
            if (mPaddles[i].step == 0) {
                if (mPaddles[i].vy <= PADDLE_LOOP_SPEED_CAP)
                    mPaddles[i].vy += PADDLE_WEAVE_VACCEL;
            } else {
                if (mPaddles[i].vy >= -PADDLE_LOOP_SPEED_CAP)
                    mPaddles[i].vy -= PADDLE_WEAVE_VACCEL;
            }
        }
        if (screenX >= PADDLE_RIGHT_TURN_X) {
            mPaddles[i].x = FX32_CONST(224);
            mPaddles[i].vx = 0;
            mPaddles[i].vy = 0;
            mPaddles[i].dir ^= 1;
            mPaddles[i].step ^= 1;
            mPaddles[i].timer = PADDLE_TURN_DELAY;
        }
    } else {
        if (screenX <= PACHINKO2_CENTER_X) {
            if (mPaddles[i].vx <= -PADDLE_BRAKE_FLOOR)
                mPaddles[i].vx += PADDLE_BRAKE;
        } else {
            if (mPaddles[i].vx >= -PADDLE_LOOP_SPEED_CAP)
                mPaddles[i].vx -= PADDLE_LOOP_ACCEL;
            if (mPaddles[i].step == 0) {
                if (mPaddles[i].vy <= PADDLE_LOOP_SPEED_CAP)
                    mPaddles[i].vy += PADDLE_WEAVE_VACCEL;
            } else {
                if (mPaddles[i].vy >= -PADDLE_LOOP_SPEED_CAP)
                    mPaddles[i].vy -= PADDLE_WEAVE_VACCEL;
            }
        }
        if (screenX <= PADDLE_LEFT_TURN_X) {
            mPaddles[i].x = FX32_CONST(32);
            mPaddles[i].vx = 0;
            mPaddles[i].vy = 0;
            mPaddles[i].dir ^= 1;
            mPaddles[i].step ^= 1;
            mPaddles[i].timer = PADDLE_TURN_DELAY;
        }
    }

    mPaddles[i].sound = Sound_PlayIfNotActive(mPaddles[i].sound, NCS_SEQARC_SYSTEM, NCS_SE_MGM_JUGEM_FLOAT, 0);
}

void dScMgPachinko2_c::Paddle_StateOrbit(int i) {
    mPaddles[i].x = FX_MUL(FX_CosIdx(mPaddles[i].angle >> 4), FX32_CONST(PADDLE_ORBIT_RADIUS)) + FX32_CONST(128.0);
    mPaddles[i].y = FX_MUL(FX_SinIdx(mPaddles[i].angle >> 4), FX32_CONST(PADDLE_ORBIT_RADIUS)) - FX32_CONST(128.0);

    if (mPaddles[i].step != 0) {
        mPaddles[i].angle -= DEG(0.3515625);
    } else {
        mPaddles[i].angle += DEG(0.3515625);
    }

    mPaddles[i].sound = Sound_PlayIfNotActive(mPaddles[i].sound, NCS_SEQARC_SYSTEM, NCS_SE_MGM_JUGEM_FLOAT, 0);
}

void dScMgPachinko2_c::Paddle_StateBoxLoop(int i) {
    int pos;
    u8 step;

    if (mPaddles[i].timer != 0) {
        mPaddles[i].timer--;
        return;
    }

    step = mPaddles[i].step;

    if (step == 0) {
        mPaddles[i].y += mPaddles[i].vy;
        pos = mPaddles[i].y >> 12;
        if (pos >= -PADDLE_BOX_BOTTOM_BRAKE_Y) {
            if (mPaddles[i].vy >= PADDLE_BRAKE_FLOOR)
                mPaddles[i].vy -= PADDLE_BRAKE;
        } else {
            if (mPaddles[i].vy <= PADDLE_LOOP_SPEED_CAP)
                mPaddles[i].vy += PADDLE_LOOP_ACCEL;
        }
        if (pos >= -PADDLE_BOX_BOTTOM_Y) {
            mPaddles[i].y = -FX32_CONST(64);
            mPaddles[i].vy = 0;
            mPaddles[i].vx = 0;
            mPaddles[i].timer = 0;
            mPaddles[i].step++;
            return;
        }
    } else if (step == 1) {
        mPaddles[i].x += mPaddles[i].vx;
        pos = mPaddles[i].x >> 12;
        if (pos >= PACHINKO2_CENTER_X) {
            if (mPaddles[i].vx >= PADDLE_BRAKE_FLOOR)
                mPaddles[i].vx -= PADDLE_BRAKE;
        } else {
            if (mPaddles[i].vx <= PADDLE_LOOP_SPEED_CAP)
                mPaddles[i].vx += PADDLE_LOOP_ACCEL;
        }
        if (pos >= PADDLE_RIGHT_TURN_X) {
            mPaddles[i].x = FX32_CONST(224);
            mPaddles[i].vy = 0;
            mPaddles[i].vx = 0;
            mPaddles[i].timer = 0;
            mPaddles[i].step++;
            return;
        }
    } else if (step == PADDLE_BOX_STEP_UP) {
        mPaddles[i].y += mPaddles[i].vy;
        pos = mPaddles[i].y >> 12;
        if (pos <= -PADDLE_BOX_TOP_BRAKE_Y) {
            if (mPaddles[i].vy <= -PADDLE_BRAKE_FLOOR)
                mPaddles[i].vy += PADDLE_BRAKE;
        } else {
            if (mPaddles[i].vy >= -PADDLE_LOOP_SPEED_CAP)
                mPaddles[i].vy -= PADDLE_LOOP_ACCEL;
        }
        if (pos <= -PADDLE_BOX_TOP_Y) {
            mPaddles[i].y = -FX32_CONST(192);
            mPaddles[i].vx = 0;
            mPaddles[i].vy = 0;
            mPaddles[i].timer = 0;
            mPaddles[i].step++;
        }
    } else {
        mPaddles[i].x += mPaddles[i].vx;
        pos = mPaddles[i].x >> 12;
        if (pos <= PACHINKO2_CENTER_X) {
            if (mPaddles[i].vx <= -PADDLE_BRAKE_FLOOR)
                mPaddles[i].vx += PADDLE_BRAKE;
        } else {
            if (mPaddles[i].vx >= -PADDLE_LOOP_SPEED_CAP)
                mPaddles[i].vx -= PADDLE_LOOP_ACCEL;
        }
        if (pos <= PADDLE_LEFT_TURN_X) {
            mPaddles[i].x = FX32_CONST(32);
            mPaddles[i].vx = 0;
            mPaddles[i].vy = 0;
            mPaddles[i].timer = 0;
            mPaddles[i].step = 0;
        }
    }

    mPaddles[i].sound = Sound_PlayIfNotActive(mPaddles[i].sound, NCS_SEQARC_SYSTEM, NCS_SE_MGM_JUGEM_FLOAT, 0);
}

void dScMgPachinko2_c::Paddle_StateSweep(int i) {
    int screenX;
    u8 dir;

    mPaddles[i].x += mPaddles[i].vx;
    dir = mPaddles[i].dir;
    screenX = mPaddles[i].x >> 12;

    if (dir != 0) {
        if (screenX >= PACHINKO2_CENTER_X) {
            if (mPaddles[i].vx >= PADDLE_BRAKE_FLOOR)
                mPaddles[i].vx -= PADDLE_BRAKE;
        } else {
            int idx = mLaneConfig;
            if (mPaddles[i].vx <= sPachinko2PaddleSweepLimits[idx][i])
                mPaddles[i].vx += PADDLE_SWEEP_ACCEL;
        }
        if (screenX >= PADDLE_RIGHT_TURN_X) {
            mPaddles[i].x = FX32_CONST(224);
            mPaddles[i].vx = 0;
            mPaddles[i].dir ^= 1;
            mPaddles[i].timer = PACHINKO_RAND(PADDLE_SWEEP_JITTER_STEPS) * PADDLE_SWEEP_JITTER_UNIT + PADDLE_TURN_DELAY;
            mPaddles[i].state = PADDLE_PAUSE;
        }
    } else {
        if (screenX <= PACHINKO2_CENTER_X) {
            if (mPaddles[i].vx <= -PADDLE_BRAKE_FLOOR)
                mPaddles[i].vx += PADDLE_BRAKE;
        } else {
            int idx = mLaneConfig;
            if (mPaddles[i].vx >= -sPachinko2PaddleSweepLimits[idx][i])
                mPaddles[i].vx -= PADDLE_SWEEP_ACCEL;
        }
        if (screenX <= PADDLE_LEFT_TURN_X) {
            mPaddles[i].x = FX32_CONST(32);
            mPaddles[i].vx = 0;
            mPaddles[i].dir ^= 1;
            mPaddles[i].timer = PACHINKO_RAND(PADDLE_SWEEP_JITTER_STEPS) * PADDLE_SWEEP_JITTER_UNIT + PADDLE_TURN_DELAY;
            mPaddles[i].state = PADDLE_PAUSE;
        }
    }

    mPaddles[i].sound = Sound_PlayIfNotActive(mPaddles[i].sound, NCS_SEQARC_SYSTEM, NCS_SE_MGM_JUGEM_FLOAT, 0);
}

void dScMgPachinko2_c::Paddle_StateDescend(int i) {
    int limit;

    mPaddles[i].y += mPaddles[i].vy;
    limit = sPachinko2PaddleDescendLimits[mLaneConfig][i];

    if ((mPaddles[i].y >> 12) >= limit) {
        mPaddles[i].y = limit << 12;
        mPaddles[i].vy = 0;

        if (i & PADDLE_THIRD_BIT) {
            if (mPaddles[i].vx > 0)
                mPaddles[i].vx = PADDLE_DESCEND_END_VX;
            else
                mPaddles[i].vx = -PADDLE_DESCEND_END_VX;
        }

        if (mLaneConfig == 1) {
            mPaddles[i].state = PADDLE_ORBIT;
            if (mPaddles[i].vx > 0)
                mPaddles[i].angle = DEG(180);
            else
                mPaddles[i].angle = 0;
        }

        if (mLaneConfig == PACHINKO2_LANES_BOX) {
            mPaddles[i].state = PADDLE_BOX_LOOP;
            mPaddles[i].vx = 0;
            if (mPaddles[i].dir != 0) {
                mPaddles[i].vy = PADDLE_SPEED_CAP;
                mPaddles[i].step = 0;
            } else {
                mPaddles[i].vy = -PADDLE_SPEED_CAP;
                mPaddles[i].step = PADDLE_BOX_STEP_UP;
            }
            return;
        }

        if (mLaneConfig == PACHINKO2_LANES_WEAVE) {
            mPaddles[i].state = PADDLE_WEAVE;
            if (i == 0)
                mPaddles[i].step = 0;
            else
                mPaddles[i].step = 1;
        }

        if (mLaneConfig == PACHINKO2_LANES_CROSS) {
            mPaddles[i].state = PADDLE_CROSS;
            if (mPaddles[i].dir != 0)
                mPaddles[i].step = 0;
            else
                mPaddles[i].step = 1;
            return;
        }
    } else {
        mPaddles[i].vy -= PADDLE_DESCEND_BRAKE;
    }

    Paddle_StateSweep(i);
}

void dScMgPachinko2_c::Paddle_StateSpawn(int idx) {
    int bit;

    if (mPaddles[idx].timer != 0) {
        mPaddles[idx].timer--;

        if ((short)mPaddles[idx].timer < 0)
            mPaddles[idx].timer = 0;

        return;
    }

    mPaddles[idx].state = PADDLE_DESCEND;

    bit = PACHINKO_COIN_FLIP();

    if (idx & 1)
        bit = mPaddles[0].dir ^ 1;

    mPaddles[idx].dir = bit;

    if (bit != 0) {
        mPaddles[idx].visible = 1;
        mPaddles[idx].x = -FX32_CONST(16);
        mPaddles[idx].vx = PADDLE_ENTER_VX;

        if (mLaneConfig == 1) {
            mPaddles[idx].vx = PADDLE_ORBIT_ENTER_VX;

            if (idx) {
                mPaddles[idx].step = mPaddles[0].step;
            } else {
                mPaddles[idx].step = PACHINKO_COIN_FLIP();
            }
        }
    } else {
        mPaddles[idx].visible = 1;
        mPaddles[idx].x = FX32_CONST(272);
        mPaddles[idx].vx = -PADDLE_ENTER_VX;

        if (mLaneConfig == 1) {
            mPaddles[idx].vx = -PADDLE_ORBIT_ENTER_VX;

            if (idx) {
                mPaddles[idx].step = mPaddles[0].step;
            } else {
                mPaddles[idx].step = PACHINKO_COIN_FLIP();
            }
        }
    }

    mPaddles[idx].y = -FX32_CONST(248);
    mPaddles[idx].ballsHeld = 0;
    mPaddles[idx].vy = FX32_CONST(2);

    mPaddles[idx].sound =
        Sound_KeepLoopingWithTrackParams(mPaddles[idx].sound, NCS_SEQARC_SYSTEM, NCS_SE_MGM_JUGEM_FLOAT, 4 /* track of the float loop */, 0, 0, ScreenXToPan(mPaddles[idx].x), 0);
}

void dScMgPachinko2_c::Paddle_UpdateAll() {
    for (int i = 0; i < PACHINKO2_NUM_PADDLES; i++) {
        if (mPaddles[i].active) {
            (this->*sPachinko2PaddleStateTable[mPaddles[i].state])(i);
            Paddle_CheckBallHits(i);
        }
    }
}

void dScMgPachinko2_c::Paddle_SpawnForLanes() {
    int n = sPachinko2PaddleCountPerLanes[mLaneConfig];
    for (int i = 0; i < n; i++) {
        mPaddles[i].active = 1;
        mPaddles[i].state = PADDLE_SPAWN;
        mPaddles[i].step = 0;
        mPaddles[i].timer = PADDLE_SPAWN_DELAY;
        mPaddles[i].sound = 0;
        mPaddles[i].spawnClear[0] = 0;
        mPaddles[i].spawnClear[1] = 0;
        mPaddles[i].hits = 0;
        mPaddles[i].flip = 0;
    }
}

void dScMgPachinko2_c::Paddle_ClearAll() {
    for (int i = 0; i < PACHINKO2_NUM_PADDLES; i++) {
        mPaddles[i].active = 0;
        mPaddles[i].visible = 0;
    }
}

void dScMgPachinko2_c::CheckCountdownEnd() {
    /* volatile: the ROM spills the fill value to the stack and reloads it;
       a literal 0 or a plain local is 8 bytes shorter (known unsolved). */
    volatile unsigned short v;
    char *dst;
    if (mCountdown != 0)
        return;
    Paddle_Stop(0);
    Paddle_Stop(1);
    Paddle_Stop(PACHINKO2_NUM_PADDLES - 1);
    mPhase = PACHINKO2_TIME_UP;
    mEndTimer = PACHINKO2_END_DELAY;
    dst = (char *)G2S_GetBG2CharPtr();
    v = 0;
    MI_CpuFill16(dst, v, PACHINKO2_BG2_BYTES);
    mResult = 0;
    Ball_ClearAll();
}

void dScMgPachinko2_c::DrawCountdown() {
    if (mCountdownShown == 0)
        return;
    Mg_DrawTopCenterCounter(mCountdown);
}

void dScMgPachinko2_c::UpdateCountdown() {
    if (mCountdown == 0)
        return;
    mCountdownTick++;
    if (mCountdownTick < PACHINKO2_FRAMES_PER_SECOND)
        return;
    mCountdownTick = 0;
    mCountdown--;
    if (mCountdown > PACHINKO2_COUNT_SOUND_2_ABOVE)
        Sound::PlayBank2_2D(NCS_SE_MGT_COUNT_TIMER_2);
    else if (mCountdown > PACHINKO2_COUNT_SOUND_1_ABOVE)
        Sound::PlayBank2_2D(NCS_SE_MGT_COUNT_TIMER_1);
    else
        Sound::PlayBank2_2D(NCS_SE_MGT_COUNT_TIMER_0);
    if (mCountdown == 0)
        mCountdownShown = 0;
}

void dScMgPachinko2_c::ClearAimLine() {
    /* volatile: the ROM spills the fill value to the stack and reloads it;
       a literal 0 or a plain local is 8 bytes shorter (known unsolved). */
    volatile unsigned short fill;
    int n = mHeldBall;
    int dx, dy;

    if (n == 0)
        return;

    dx = PACHINKO2_LAUNCH_X - (mBalls[n - 1].x >> 12);
    dy = PACHINKO2_LAUNCH_Y - (mBalls[n - 1].y >> 12);

    if (dx < -PACHINKO2_LAUNCH_RADIUS)
        return;
    if (dx > PACHINKO2_LAUNCH_RADIUS)
        return;
    if (dy < -PACHINKO2_LAUNCH_RADIUS)
        return;
    if (dy > PACHINKO2_LAUNCH_RADIUS)
        return;
    if (mBalls[n - 1].state != BALL_FLYING)
        return;

    mHeldBall = 0;
    {
        char *dst = (char *)G2S_GetBG2CharPtr();
        fill = 0;
        MI_CpuFill16(dst, fill, PACHINKO2_BG2_BYTES);
    }
}

#pragma push
/* Kept: without opt_loop_invariants off the hoisted x >> 3 and x & 7 swap
 * order and the row and column take other registers (10 of 32 words).
 * Plain (x - 1 + j, y - 1 + i) bodies with it on are 31 words: the ROM
 * spills the shared 0 for j to the stack (measured #821). */
/* Kept (#821 r79): x, lo, hi and col recomputed in the inner loop, do-while loops and an x
   counter are 10, 10 and 34 words off of 32. */
#pragma opt_loop_invariants off
void dScMgPachinko2_c::PlotSubBg2Pixels(int a1, int a2, int a3) {
    int i, j, x, lo, hi, col, row, yb, s;
    u32 *bp;
    s = a1;
    for (i = 0; i < PLOT_DOT_SIZE; i++) {
        x = a2 - 1 + i;
        lo = x & PACHINKO2_TILE_PIXEL_MASK;
        hi = x >> 3;
        col = lo * 4;
        for (j = 0; j < PLOT_DOT_SIZE; j++) {
            row = hi * 32;
            yb = s - 1;
            a1 = yb + j;
            bp = (u32 *)G2S_GetBG2CharPtr();
            u32 *cell = (u32 *)((char *)(bp + (row + (a1 >> 3)) * 8) + col);
            *cell |= a3 << ((a1 & PACHINKO2_TILE_PIXEL_MASK) * 4);
        }
    }
}
#pragma pop

/* The same guide line as dScMgPachinko_c::DrawAimLine, its twin: two
 * segments from the fixed pivots (0x6c, 0x22) and (0x94, 0x22). */
void dScMgPachinko2_c::DrawAimLine() {
    int k;
    int tx;
    int ty;
    int idx;
    volatile unsigned short fill; /* fill value; see StartRoundEnd */
    int cx;
    int cy;
    int dx;
    int dy;
    int adx;
    int ady;

    if (mHeldBall == 0)
        return;
    idx = mHeldBall - 1;
    if (mBalls[idx].x != mBalls[idx].prevX || mBalls[idx].y != mBalls[idx].prevY) {
        char *dst = (char *)G2S_GetBG2CharPtr();
        fill = 0;
        MI_CpuFill16(dst, fill, PACHINKO2_BG2_BYTES);

        for (k = 0; k < AIM_NUM_SEGMENTS; k++) {
            if (k == 0) {
                cx = AIM_LEFT_PIVOT_X;
                tx = mBalls[idx].x >> 12;
                cy = AIM_PIVOT_Y;
                ty = mBalls[idx].y >> 12;
                if (ty >= AIM_PIVOT_Y)
                    ty += AIM_LINE_OFFSET;
                else
                    ty -= AIM_LINE_OFFSET;
                tx -= AIM_LINE_OFFSET;
            } else {
                cx = AIM_RIGHT_PIVOT_X;
                tx = mBalls[idx].x >> 12;
                cy = AIM_PIVOT_Y;
                ty = mBalls[idx].y >> 12;
                if (ty >= AIM_PIVOT_Y)
                    ty += AIM_LINE_OFFSET;
                else
                    ty -= AIM_LINE_OFFSET;
                tx += AIM_LINE_OFFSET;
            }
            dx = tx - cx;
            adx = dx;
            if (dx < 0)
                adx = -dx;
            dy = ty - cy;
            ady = dy;
            if (dy < 0)
                ady = -dy;

            if (adx >= ady) {
                mGuideStep = adx / 2;
                for (;;) {
                    if (dx == 0) {
                        PlotSubBg2Pixels(cx, cy, AIM_LINE_COLOR);
                        break;
                    } else if (dx > 0) {
                        cx++;
                        mGuideStep += ady;
                        if (mGuideStep > adx) {
                            if (dy >= 0)
                                cy++;
                            else
                                cy--;
                            mGuideStep -= adx;
                        }
                        PlotSubBg2Pixels(cx, cy, AIM_LINE_COLOR);
                        if (cx == tx)
                            break;
                    } else {
                        cx--;
                        mGuideStep += ady;
                        if (mGuideStep > adx) {
                            if (dy >= 0)
                                cy++;
                            else
                                cy--;
                            mGuideStep -= adx;
                        }
                        PlotSubBg2Pixels(cx, cy, AIM_LINE_COLOR);
                        if (cx == tx)
                            break;
                    }
                }
            } else {
                mGuideStep = ady / 2;
                for (;;) {
                    if (dy == 0) {
                        PlotSubBg2Pixels(cx, cy, AIM_LINE_COLOR);
                        break;
                    } else if (dy > 0) {
                        cy++;
                        mGuideStep += adx;
                        if (mGuideStep > ady) {
                            if (dx >= 0)
                                cx++;
                            else
                                cx--;
                            mGuideStep -= ady;
                        }
                        PlotSubBg2Pixels(cx, cy, AIM_LINE_COLOR);
                        if (cy == ty)
                            break;
                    } else {
                        cy--;
                        mGuideStep += adx;
                        if (mGuideStep > ady) {
                            if (dx >= 0)
                                cx++;
                            else
                                cx--;
                            mGuideStep -= ady;
                        }
                        PlotSubBg2Pixels(cx, cy, AIM_LINE_COLOR);
                        if (cy != ty)
                            continue;
                        break;
                    }
                }
            }
        }
    }
    mBalls[idx].prevX = mBalls[idx].x;
    mBalls[idx].prevY = mBalls[idx].y;
}

void dScMgPachinko2_c::Ball_HitAt(int x, int z, int d) {
    int i;
    for (i = 0; i < PACHINKO2_NUM_BALLS; i++) {
        if (mBalls[i].active == 0) {
            mBalls[i].active = 1;
            mBalls[i].state = BALL_SCORED;
            mBalls[i].timer = BALL_SCORED_FRAMES;
            mBalls[i].visible = 1;
            mBalls[i].sprite = 0;
            if (d != 0)
                mBalls[i].angle = DEG(292.5);
            else
                mBalls[i].angle = DEG(247.5);
            mBalls[i].x = x << 12;
            mBalls[i].y = (z - BALL_SCORED_Y_OFFSET) << 12;
            mBalls[i].vx = FX_MUL(FX_CosIdx(mBalls[i].angle >> 4), BALL_SCORED_SPEED);
            mBalls[i].vy = FX_MUL(FX_SinIdx(mBalls[i].angle >> 4), BALL_SCORED_SPEED);
            mBalls[i].gravity = 0;
            Sound::PlayBank2_2D(NCS_SE_MGM_BALL_COUNT);
            return;
        }
    }
}

/* Bounce the ball at y=168: reverse and quarter vertical velocity, stop
 * horizontal motion, reset animation and play the sound at the ball's x. */
void dScMgPachinko2_c::Ball_Bounce(int i) {
    mBalls[i].state = BALL_HOP;
    mBalls[i].vy = -mBalls[i].vy >> 2;
    mBalls[i].vx = 0;
    mBalls[i].timer = 0;
    mBalls[i].animStep = 0;
    mBalls[i].y = FX32_CONST(168);
    PlayBank2AtScreenX(NCS_SE_MGM_BALL_GRND, mBalls[i].x);
}

void dScMgPachinko2_c::Ball_ClearAll() {
    for (int i = 0; i < PACHINKO2_NUM_BALLS; i++) {
        mBalls[i].visible = 0;
        mBalls[i].active = 0;
    }
}

void dScMgPachinko2_c::Ball_DrawAll() {
    int i;
    for (i = 0; i < PACHINKO2_NUM_BALLS; i++) {
        if (mBalls[i].visible != 0) {
            int x = mBalls[i].x >> 12;
            unsigned char t = mBalls[i].sprite;
            int y = mBalls[i].y >> 12;
            if (t != 0) {
                Mg_RenderSpriteBoth(sPachinko2BallCountSprites[t - 1], x, y, -1, -1);
            } else {
                Mg_RenderSpriteBothScaled(sPachinko2BallSprite, x, y, -1, -1, FX32_CONST(1.0),
                                          mBalls[i].rotation);
            }
        }
    }
}

void dScMgPachinko2_c::Ball_UpdateAll() {
    int i;
    for (i = 0; i < PACHINKO2_NUM_BALLS; i++) {
        if (mBalls[i].active != 0) {
            unsigned char k = mBalls[i].state;
            (this->*sPachinko2BallStateTable[k].pmf)(i);
        }
    }
}

void dScMgPachinko2_c::StartCountdown() {
    if (mCountdownArmed != 0)
        return;
    mCountdown = PACHINKO2_ROUND_SECONDS;
    mCountdownTick = 0;
    mCountdownShown = 1;
    mCountdownArmed++;
}

void dScMgPachinko2_c::Ball_StateWaitGrab(int i) {
    u8 slot;
    int touched;
    int dx, dy;

    touched = 0;
    slot = gActivePlayerSlot;
    if (gTouchInfo[slot].held) {
        if (gTouchInfo[slot].edge)
            touched = 1;
    }
    if (touched != 0) {
        dx = (mBalls[i].x >> 12) - gTouchInfo[slot].x;
        dy = (mBalls[i].y >> 12) - gTouchInfo[slot].y;
        mBalls[i].state = BALL_AIM;
        mBalls[i].px = dx << 12;
        mBalls[i].py = dy << 12;
        mBalls[i].spawnClear = 0;
    }
    DrawAimLine();
}

/* dScMgPachinko2_c ball i under a live pen record: while the pen is down the
   ball follows the pen (x/y = pen + held offset, clamped to the field, offset
   re-derived); on release it aims the ball at (0x80, 0x20) and launches it.
   Touch record reads: the pen y is gTouchInfo[idx].y at both sites, but the
   pen x is still a volatile byte read through a flat byte view of gTouchInfo
   strided by 4. That is a launder, kept because nothing natural reaches the
   ROM: plain gTouchInfo[idx].x/.y at both sites is 16 words off (r3/r6
   colouring at the first site, the literal hoisting at the second), a
   volatile TouchInfo at both 165, a volatile &gTouchInfo[idx].x 14.
   Re-measured (#821, 2026-11-16): typed gTouchInfo[idx].x at the first site
   alone is 5 words off (r3/r6 swapped) with y read first, y declared first,
   the shift operands swapped or u8 locals; read inline 9; through a
   TouchInfo reference 0x374. Typed at the second site alone is 11.
   (#821 r109: with y typed, x typed at the first site is 5 words off, at
   the second 11, at both 16; the second site's y must index by idx --
   gTouchInfo[gActivePlayerSlot].y there is 200 words off.) */
void dScMgPachinko2_c::Ball_StateAim(int i) {
    int idx = gActivePlayerSlot;

    if (gTouchInfo[idx].held != 0) {
        int sx;
        int sy;
        int dx;
        int dy;
        int dist;
        int sq;
        int prev;
        /* Kept (#821 r79): inline TouchX/TouchY(slot) accessors returning int or u8, at both
           sites or either alone, are 16 words off. */
        int tx = ((volatile u8 *)&gTouchInfo->x)[idx * 4];
        int ty = gTouchInfo[idx].y;

        this->mBalls[i].x = this->mBalls[i].px + (tx << 12);
        this->mBalls[i].y = this->mBalls[i].py + (ty << 12);
        sx = this->mBalls[i].x >> 12;
        sy = this->mBalls[i].y >> 12;
        if (sx >= BALL_DRAG_MAX_X) {
            this->mBalls[i].x = FX32_CONST(248);
        }
        if (sx <= BALL_DRAG_MIN_X) {
            this->mBalls[i].x = FX32_CONST(8);
        }
        if (sy >= BALL_DRAG_MAX_Y) {
            this->mBalls[i].y = FX32_CONST(184);
        }
        if (sy <= BALL_DRAG_MIN_Y) {
            this->mBalls[i].y = FX32_CONST(8);
        }
        {
            int nx =
                (this->mBalls[i].x >> 12) - ((volatile u8 *)&gTouchInfo->x)[gActivePlayerSlot * 4];
            int ny = (this->mBalls[i].y >> 12) - gTouchInfo[idx].y;
            this->mBalls[i].px = nx << 12;
            this->mBalls[i].py = ny << 12;
        }

        dy = PACHINKO2_LAUNCH_X - (this->mBalls[i].x >> 12);
        dx = PACHINKO2_LAUNCH_Y - (this->mBalls[i].y >> 12);
        dist = dy * dy + dx * dx;
        sq = cstd::sqrt(dist);
        prev = this->mBalls[i].prevDist;
        this->mBalls[i].prevDist = sq;
        if (sq > prev) {
            if (sq > prev + BALL_PULL_FAST_DELTA) {
                this->mBalls[i].sound = Sound_PlayIfNotActive(this->mBalls[i].sound, NCS_SEQARC_SYSTEM, NCS_SE_MGM_PCH_HIKU, 0);
            } else {
                this->mBalls[i].sound = Sound_PlayIfNotActive(this->mBalls[i].sound, NCS_SEQARC_SYSTEM, NCS_SE_MGM_PCH_TAME, 0);
            }
        }
    } else {
        int dy;
        int dx;
        int dist;
        int sq;

        this->mBalls[i].state = BALL_FLYING;
        dy = PACHINKO2_LAUNCH_X - (this->mBalls[i].x >> 12);
        dx = PACHINKO2_LAUNCH_Y - (this->mBalls[i].y >> 12);
        dist = dy * dy + dx * dx;
        sq = cstd::sqrt(dist);
        if (sq >= BALL_MIN_PULL) {
            this->mBalls[i].angle = cstd::atan2(dx, dy);
            this->mBalls[i].speed = cstd::sqrt(dist) << 8;
            this->mBalls[i].speed += this->mBalls[i].speed >> 3;
            this->mBalls[i].speed += FX32_CONST(1.5);
            if (this->mBalls[i].speed >= FX32_CONST(9.25)) {
                this->mBalls[i].speed = FX32_CONST(9.25);
            }
            this->mNextBallDelay = this->mBalls[i].speed >> 11;
            this->mNextBallDelay += this->mNextBallDelay >> 1;
            if (this->mNextBallDelay == 0) {
                this->mNextBallDelay = 1;
            }
            {
                fx16 c = FX_CosIdx(this->mBalls[i].angle >> 4);
                this->mBalls[i].vx = FX_MUL(c, this->mBalls[i].speed);
            }
            {
                fx16 s = FX_SinIdx(this->mBalls[i].angle >> 4);
                this->mBalls[i].vy = FX_MUL(s, this->mBalls[i].speed);
            }
            this->mBalls[i].timer = 0;
            this->mBalls[i].spin = this->mBalls[i].vx >> 2;
            if (sq >= BALL_STRONG_PULL) {
                Sound::PlayBank2_2D(NCS_SE_MGM_PCH_BALL2);
            } else {
                Sound::PlayBank2_2D(NCS_SE_MGM_PCH_BALL1);
            }
        } else {
            this->mBalls[i].x = FX32_CONST(128);
            this->mBalls[i].y = FX32_CONST(40);
            this->mBalls[i].state = 0;
        }
    }
    DrawAimLine();
}

void dScMgPachinko2_c::Ball_StateFlying(int i) {
    int screenX, screenY;

    if (FX_SinIdx((u16)mBalls[i].angle >> 4) <= 0) {
        {
            fx16 c = FX_CosIdx((u16)mBalls[i].angle >> 4);
            mBalls[i].x += FX_MUL(c, mBalls[i].speed);
        }
        {
            fx16 s = FX_SinIdx(mBalls[i].angle >> 4);
            mBalls[i].y += FX_MUL(s, mBalls[i].speed);
        }

        mBalls[i].gravity += BALL_GRAVITY_STEP;

        mBalls[i].speed -= mBalls[i].gravity;

        if (mBalls[i].gravity >= FX32_CONST(0.375)) {
            mBalls[i].gravity = FX32_CONST(0.375);
        }

        if (mBalls[i].speed < 0) {
            mBalls[i].state = BALL_TUMBLE;
            mBalls[i].speed = 0;
            mBalls[i].gravity = 0;
            mBalls[i].vy = 0;
            mBalls[i].vx = 0;
        }
    } else {
        mBalls[i].x += mBalls[i].vx;
        mBalls[i].y += mBalls[i].vy;
        mBalls[i].gravity += BALL_GRAVITY_STEP;
        mBalls[i].vy += mBalls[i].gravity;

        {
            int v = mBalls[i].vx;
            int nv;
            if (v > 0) {
                nv = v - BALL_FRICTION_VX;
                if (nv <= 0)
                    nv = 0;
            } else if (v < 0) {
                nv = v + BALL_FRICTION_VX;
                if (nv >= 0)
                    nv = 0;
            } else {
                mBalls[i].state = BALL_TUMBLE;
                mBalls[i].speed = 0;
                mBalls[i].gravity = 0;
                mBalls[i].vx = 0;
                return;
            }
            mBalls[i].vx = nv;
        }
    }

    screenX = mBalls[i].x >> 12;
    screenY = mBalls[i].y >> 12;
    mBalls[i].rotation += (u16)mBalls[i].spin;

    if (screenY <= -BALL_OFFSCREEN_TOP_Y || screenY >= BALL_OFFSCREEN_BOTTOM_Y) {
        mBalls[i].state = BALL_REMOVE;
    }
    if (screenX >= BALL_OFFSCREEN_RIGHT_X || screenX <= -BALL_OFFSCREEN_LEFT_X) {
        mBalls[i].state = BALL_REMOVE;
    }

    ClearAimLine();
    if (mHeldBall != 0) {
        DrawAimLine();
    }
}

void dScMgPachinko2_c::Ball_StateTumble(int i) {
    int screenX, screenY;
    mBalls[i].x += mBalls[i].vx;
    mBalls[i].y += mBalls[i].vy;
    mBalls[i].gravity += BALL_TUMBLE_GRAVITY_STEP;
    mBalls[i].vy += mBalls[i].gravity;
    mBalls[i].rotation += (u16)mBalls[i].spin;
    if (mBalls[i].vy >= FX32_CONST(8))
        mBalls[i].vy = FX32_CONST(8);
    screenX = mBalls[i].x >> 12;
    screenY = mBalls[i].y >> 12;
    if (screenY <= -BALL_OFFSCREEN_TOP_Y)
        mBalls[i].state = BALL_REMOVE;
    if (screenX >= BALL_OFFSCREEN_RIGHT_X || screenX <= -BALL_OFFSCREEN_LEFT_X)
        mBalls[i].state = BALL_REMOVE;
    if (screenY >= BALL_GROUND_Y)
        Ball_Bounce(i);
}

void dScMgPachinko2_c::Ball_StateHop(int i) {
    int prevVy;
    int screenX;
    int screenY;

    mBalls[i].y += mBalls[i].vy;
    prevVy = mBalls[i].vy;
    mBalls[i].vy += BALL_HOP_GRAVITY;

    if (prevVy < 0 && mBalls[i].vy >= 0) {
        mBalls[i].rotation = 0;
        screenX = mBalls[i].x >> 12;
        if (screenX > PACHINKO2_CENTER_X) {
            mBalls[i].facingRight = 1;
            mBalls[i].sprite = BALL_SPRITE_WALK_RIGHT;
            mBalls[i].vx = BALL_WALK_VX;
        } else if (screenX < PACHINKO2_CENTER_X) {
            mBalls[i].facingRight = 0;
            mBalls[i].sprite = 1;
            mBalls[i].vx = -BALL_WALK_VX;
        } else {
            if (PACHINKO_COIN_FLIP() != 0) {
                mBalls[i].facingRight = 1;
                mBalls[i].sprite = BALL_SPRITE_WALK_RIGHT;
                mBalls[i].vx = BALL_WALK_VX;
            } else {
                mBalls[i].facingRight = 0;
                mBalls[i].sprite = 1;
                mBalls[i].vx = -BALL_WALK_VX;
            }
        }
    }

    screenY = mBalls[i].y >> 12;
    if (screenY >= BALL_GROUND_Y) {
        mBalls[i].y = FX32_CONST(168);
        mBalls[i].state = BALL_WALK_OFF;
    }
}

void dScMgPachinko2_c::Ball_StateWalkOff(int i) {
    mBalls[i].timer++;
    if (mBalls[i].timer >= BALL_WALK_TICKS) {
        mBalls[i].timer = 0;
        mBalls[i].animStep++;
        if (mBalls[i].animStep >= BALL_WALK_FRAMES)
            mBalls[i].animStep = 0;
    }

    mBalls[i].sprite = sPachinko2BallWalkOffSprites[mBalls[i].animStep];
    if (mBalls[i].facingRight != 0)
        mBalls[i].sprite += BALL_SPRITE_RIGHT_OFFSET;

    mBalls[i].x += mBalls[i].vx;

    int x = mBalls[i].x >> 12;
    if (x >= BALL_WALKOFF_MAX_X || x <= -BALL_WALKOFF_MIN_X)
        mBalls[i].state = BALL_REMOVE;
}

void dScMgPachinko2_c::Ball_StateRemove(int idx) {
    mBalls[idx].active = 0;
    mBalls[idx].visible = 0;
}

void dScMgPachinko2_c::Ball_StateScored(int i) {
    mBalls[i].x += mBalls[i].vx;
    mBalls[i].y += mBalls[i].vy;
    mBalls[i].gravity += BALL_GRAVITY_STEP;
    mBalls[i].vy += mBalls[i].gravity;

    if (mBalls[i].vy >= FX32_CONST(8))
        mBalls[i].vy = FX32_CONST(8);

    if (mBalls[i].timer != 0) {
        mBalls[i].timer--;
        if (mBalls[i].timer == BALL_SCORED_POPUP_AT) {
            Popup_Spawn(mBalls[i].x, mBalls[i].y, Mg_GetSubmittedScore() + 1);
            Mg_SubmitScore(Mg_GetSubmittedScore() + 1);
        }
    }

    if ((mBalls[i].y >> 12) < BALL_GROUND_Y)
        return;

    Ball_Bounce(i);
}

void dScMgPachinko2_c::UpdateNextBall() {
    int i;
    if (mNextBallDelay == 0)
        return;
    mNextBallDelay--;
    if ((short)mNextBallDelay > 0)
        return;
    mNextBallDelay = 0;
    for (i = 0; i < PACHINKO2_NUM_BALLS; i++) {
        if (mBalls[i].active == 0) {
            mBalls[i].active = 1;
            mBalls[i].visible = 1;
            mBalls[i].state = BALL_WAIT_GRAB;
            mBalls[i].gravity = 0;
            mBalls[i].x = FX32_CONST(128);
            mBalls[i].y = FX32_CONST(40);
            mBalls[i].px = 0;
            mBalls[i].py = 0;
            mBalls[i].spawnClear = 0;
            mBalls[i].vx = 0;
            mBalls[i].vy = 0;
            mBalls[i].timer = 0;
            mBalls[i].rotation = 0;
            mBalls[i].spin = 0;
            mBalls[i].sprite = 0;
            mBalls[i].animStep = 0;
            mBalls[i].facingRight = 0;
            mBalls[i].sound = 0;
            mBalls[i].prevDist = BALL_INITIAL_PREV_DIST;
            mHeldBall = i + 1;
            if (mBallDealt != 0) {
                Sound::PlayBank2_2D(NCS_SE_MGM_TAMAIRE_LOAD_BALL);
                return;
            }
            mBallDealt += 1;
            return;
        }
    }
}

void dScMgPachinko2_c::ResetRound() {
    int i;
    int j;
    mPhase = PACHINKO2_SETUP;
    for (i = 0; i < PACHINKO2_NUM_BALLS; i++) {
        mBalls[i].x = 0;
        mBalls[i].y = 0;
        mBalls[i].prevX = 0;
        mBalls[i].prevY = 0;
        mBalls[i].speed = 0;
        mBalls[i].gravity = 0;
        mBalls[i].angle = 0;
        mBalls[i].timer = 0;
        mBalls[i].active = 0;
        mBalls[i].state = BALL_WAIT_GRAB;
        mBalls[i].visible = 0;
    }
    for (j = 0; j < PACHINKO2_NUM_SPARKS; j++) {
        mHitFx[j].active = 0;
        mHitFx[j].visible = 0;
    }
    mEndTimer = 0;
    mUnusedTimer = 0;
    mResult = 0;
    mCountdownArmed = 0;
    mCountdownTick = 0;
    mCountdownShown = 0;
    mBallDealt = 0;
    Mg_SubmitScore(0);
    Paddle_ClearAll();
    Cup_HideAll();
}

/* Slot 18, overriding dScMgBase_c::StartRound(int). That name is a
   placeholder borrowed from dActor_c by slot index. */
void dScMgPachinko2_c::StartRound(int n) {
    /* Reading through `ro` keeps mwcc from holding &mLevel in a register,
       which costs a word: plain mLevel++ and mLevel = mLevel + 1 both build
       add r2, r4, #0xbc and come out 4 bytes long. The twin
       (d_s_mg_pachinko.cpp) keeps the same read. */
    const dScMgPachinko2_c *ro = this;

    mPhase = PACHINKO2_SETUP;
    if (n == MG_STATE_RESULTS) {
        mLevel = ro->mLevel + 1;
        if (mLevel > PACHINKO2_MAX_LEVEL)
            mLevel = PACHINKO2_MAX_LEVEL;
    } else {
        mLevel = 0;
        /* dead clamp, kept: dropping it changes the code */
        if (mLevel > PACHINKO2_MAX_LEVEL)
            mLevel = PACHINKO2_MAX_LEVEL;
    }
    FreeGfxSlotsById(MG_BANNER_NONE);
    ResetRound();
}

/* Slot 9. */
s32 dScMgPachinko2_c::Render() {
    DrawTopRecord();
    DrawScore();
    DrawCountdown();
    Spark_DrawAll();
    Popup_DrawAll();
    Ball_DrawAll();
    Paddle_DrawAll();
    CupSlot_DrawAll();
    return 1;
}

/* Slot 6. mPhase selects which helpers run this frame. */
s32 dScMgPachinko2_c::Behavior() {
    switch (mPhase) {
    case PACHINKO2_SETUP:
        ChooseLaneConfig();
        Paddle_SpawnForLanes();
        Cup_ShowAll();
        mNextBallDelay = PACHINKO2_FIRST_BALL_DELAY;
        mPhase = PACHINKO2_PLAY;
        break;
    case PACHINKO2_PLAY:
        if (mPromptBlinkCount == 0) {
            mPromptEnabled = 1;
            mPromptBlinkCount = 1;
            mPromptBlinkTimer = 0;
        }
        UpdateCountdown();
        StartCountdown();
        UpdateNextBall();
        Ball_UpdateAll();
        Paddle_UpdateAll();
        Cup_DrawAll();
        Spark_UpdateAll();
        CheckCountdownEnd();
        break;
    case PACHINKO2_TIME_UP:
        Ball_UpdateAll();
        Paddle_UpdateAll();
        Cup_DrawAll();
        Spark_UpdateAll();
        CheckRoundOver();
        Popup_UpdateAll();
        break;
    case PACHINKO2_RESULTS:
        Ball_UpdateAll();
        Paddle_UpdateAll();
        Cup_DrawAll();
        Popup_UpdateAll();
        if (mEndTimer != 0) {
            mEndTimer--;
            if ((s16)mEndTimer <= 0) {
                Mg_SetSharedState(MG_STATE_RESULTS);
                mPromptEnabled = 0;
            }
        }
        break;
    }
    return 1;
}

/* Slot 0. Loads both screens' backgrounds and OBJ graphics, then runs the
   three helpers and the two stores of Behavior's case 0. */
s32 dScMgPachinko2_c::InitResources() {
    char *b;
    char *dst;
    /* volatile: the ROM stores each fill value to the stack and reloads it */
    volatile u16 fill;
    volatile u16 tile;
    void *objChar;
    void *objPltt;
    void *f;
    int n;
    int y;
    int x;

    gMainScreenLayers |= DISPLAY_LAYER_BG3; /* main BG3 on */
    G2_SetBG3Priority(1);
    G2_BG3Mosaic(0);
    G2_SetBG3Offset(0, 0);
    G2_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9000,
                         GX_BG_CHARBASE_0x10000);

    f = LoadFile(ASSET_D_2D_MG_BG_PACHINKO_UP_NCG_BIN);
    DecompressLZ16(f, G2_GetBG3CharPtr());
    Deallocate(f);

    f = LoadFile(ASSET_D_2D_MG_BG_PACHINKO_UP_NCL_BIN);
    GX_LoadBGPltt(f, PACHINKO2_BG_PLTT_OFFSET, PACHINKO2_BG_PLTT_BYTES);
    Deallocate(f);

    f = LoadFile(ASSET_D_2D_MG_BG_PACHINKO_UP_NSC_BIN);
    GX_LoadBG3Scr(f, 0, PACHINKO2_SCREEN_BYTES);
    Deallocate(f);

    objChar = LoadFile(ASSET_D_2D_MG_PACHINKO_NCG_BIN);
    objPltt = LoadFile(ASSET_D_2D_MG_PACHINKO_NCL_BIN);
    DecompressLZ16(objChar, G2_GetOBJCharPtr());
    GX_LoadOBJPltt(objPltt, 0, PACHINKO2_OBJ_PLTT_BYTES);

    gSubScreenLayers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2 | DISPLAY_LAYER_BG3;
    G2S_SetBG2Priority(0);
    G2S_BG2Mosaic(0);
    G2S_SetBG2Offset(0, 0);
    G2S_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x2000,
                          GX_BG_CHARBASE_0x18000);

    b = (char *)G2S_GetBG2CharPtr();
    fill = 0;
    MI_CpuFill16(b, fill, PACHINKO2_BG2_BYTES);

    n = 0;
    for (y = 0; y < PACHINKO2_SCREEN_ROWS; y++) {
        for (x = 0; x < PACHINKO2_SCREEN_COLS; x++) {
            dst = (char *)((u16 *)G2S_GetBG2ScrPtr() + x + y * 0x20);
            tile = n;
            MI_CpuFill16(dst, tile, sizeof(u16));
            n++;
        }
    }

    InitBrush(0, MG_BRUSH_BG2, 0);

    G2S_SetBG3Priority(2) /* BG3 priority */;
    G2S_BG3Mosaic(0);
    G2S_SetBG3Offset(0, 0);
    G2S_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x1000,
                          GX_BG_CHARBASE_0x08000);

    f = LoadFile(ASSET_D_2D_MG_BG_PACHINKO_DOWN_NCG_BIN);
    DecompressLZ16(f, G2S_GetBG3CharPtr());
    Deallocate(f);

    f = LoadFile(ASSET_D_2D_MG_BG_PACHINKO_DOWN_NCL_BIN);
    GXS_LoadBGPltt(f, PACHINKO2_BG_PLTT_OFFSET, PACHINKO2_BG_PLTT_BYTES);
    Deallocate(f);

    f = LoadFile(ASSET_D_2D_MG_BG_PACHINKO_DOWN_NSC_BIN);
    GXS_LoadBG3Scr(f, 0, PACHINKO2_SCREEN_BYTES);
    Deallocate(f);

    G2S_SetBG0Priority(1);
    G2S_BG0Mosaic(0);
    G2S_SetBG0Offset(0, 0);
    G2S_SetBG0Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x3000,
                      GX_BG_CHARBASE_0x08000, GX_BG_EXTPLTT_01);

    f = LoadFile(ASSET_D_2D_HEI_TOP_DOWN_NSC_BIN);
    GXS_LoadBG0Scr(f, 0, PACHINKO2_SCREEN_BYTES);
    Deallocate(f);

    DecompressLZ16(objChar, G2S_GetOBJCharPtr());
    GXS_LoadOBJPltt(objPltt, 0, PACHINKO2_OBJ_PLTT_BYTES);
    Deallocate(objChar);
    Deallocate(objPltt);

    ResetRound();
    ChooseLaneConfig();
    Paddle_SpawnForLanes();
    Cup_ShowAll();
    Mg_SetTopScreenYOffset(0x20); /* top screen y offset, px */

    mRunDuringFade = 1;
    mNextBallDelay = PACHINKO2_FIRST_BALL_DELAY;
    mPhase = PACHINKO2_PLAY;
    return 1;
}

dScMgPachinko2_c *dScMgPachinko2_c_classInit(void) {
    return new dScMgPachinko2_c;
}

BaseSpawnInfo<dScMgPachinko2_c> g_profile_MG_TAMAIRE = {dScMgPachinko2_c_classInit, 0x171, 0x171};

/* The three state tables, defined in retail copy order: the 8-row ball
   table, the 15-row paddle table, then the 5-row cup table. mwcc emits
   __sinit_d_s_mg_pachinko2.cpp from these definitions, copying the ROM
   .data records. */
Entry sPachinko2BallStateTable[8] = {
    {&dScMgPachinko2_c::Ball_StateWaitGrab}, {&dScMgPachinko2_c::Ball_StateAim},
    {&dScMgPachinko2_c::Ball_StateFlying},   {&dScMgPachinko2_c::Ball_StateTumble},
    {&dScMgPachinko2_c::Ball_StateHop},      {&dScMgPachinko2_c::Ball_StateWalkOff},
    {&dScMgPachinko2_c::Ball_StateRemove},   {&dScMgPachinko2_c::Ball_StateScored},
};
PMF sPachinko2PaddleStateTable[15] = {
    &dScMgPachinko2_c::Paddle_StateSpawn,       &dScMgPachinko2_c::Paddle_StateDescend,
    &dScMgPachinko2_c::Paddle_StateSweep,       &dScMgPachinko2_c::Paddle_StateBoxLoop,
    &dScMgPachinko2_c::Paddle_StateOrbit,       &dScMgPachinko2_c::Paddle_StateWeave,
    &dScMgPachinko2_c::Paddle_StateCross,       &dScMgPachinko2_c::Paddle_StatePause,
    &dScMgPachinko2_c::Paddle_StateKnockedDown, &dScMgPachinko2_c::Paddle_StateFallToGround,
    &dScMgPachinko2_c::Paddle_StateSwing,       &dScMgPachinko2_c::Paddle_StateRiseHome,
    &dScMgPachinko2_c::Paddle_StateGather,      &dScMgPachinko2_c::Paddle_StateDropBalls,
    &dScMgPachinko2_c::Paddle_StateFlyAway,
};
Entry sPachinko2CupStateTable[5] = {
    {&dScMgPachinko2_c::Cup_StateInit},    {&dScMgPachinko2_c::Cup_StateWait},
    {&dScMgPachinko2_c::Cup_StateHopLeft}, {&dScMgPachinko2_c::Cup_StateHopRight},
    {&dScMgPachinko2_c::Cup_StateDecide},
};

int sPanelPuzzle3[4];
