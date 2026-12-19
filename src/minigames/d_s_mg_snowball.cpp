//cpp
/* dScMgSnowball_c -- the snowball-rolling minigame scene: 43 functions, the destructor, eight virtual overrides, the
 * constructor and the helpers they call, including the per-element helpers for
 * the 0x32-element array at this+0xbe94, and last the factory
 * dScMgSnowball_c_classInit.
 * The constructor and the 18 functions after it were separate
 * one-function files (the constructor through Bit_InitAll).
 *
 * Functions run in ROM order under `#pragma defer_codegen off`; removing it
 * breaks five functions and the section order. The two bracketed optimizer
 * pragmas are needed too, and so is the include order (see below).
 *
 * The helpers whose first parameter was the scene are now members of
 * dScMgSnowball_c, including the 17 per-element helpers dispatched through
 * the PMF tables sSnowballBitStateTable/38/50/70 (8-byte {function, 0}
 * records). __sinit_d_s_mg_snowball.cpp copies them. GetBG2CharPtr and
 * GetBG3ScrPtr stay spelled.
 */

// leftovers:
// - Measured residue, each with a note at the site: DrawCourseColumn's
//   volatile tile locals and SNOW_OFF row arithmetic, and the
//   opt_common_subs / opt_strength_reduction brackets. Neither pragma can be
//   stated once for the file (#821 r43): opt_common_subs off from the top
//   un-matches 18 functions, opt_strength_reduction off from the top 8.
/* Runtime asset handles resolved through the overlay 0 file table. */
enum dScMgSnowball_c_AssetId {
    ASSET_D_2D_MG_BG_YUKA_NSC_BIN = 0x00ac,
    ASSET_D_2D_MG_BG_YUKIDAMA_NCG_BIN = 0x00ad
};

#pragma defer_codegen off

#include "common.h"
#include "dScMgSnowball_c.h"
#include "nitro/hw/registers.h"
#include "nitro/gx/gx_bgcnt.h"
#include "nitro/gx/g2.h"
#include "nitro/gx/gx.h"
#include "SpawnInfo.h"
#include "types.h"
#include "nitro/os/cache.h"
#include "nitro/gx/gx_load.h"
#include "cstd.h"
#include "decl_common.h"
#include "math/Quaternion.h"
#include "LevelRng.h"
#include "Sound.h"
#include "dScMgBase_c.h"
#include "Particle__System.h"
#include "ParticleIds.h"
#include "PlayerInput.h"
#include "nitro/fx/fx.h"
#include "math/Approach.h"
#include "OamAttr.h"
#include "Vector2.h"
#include "nitro/gx/g3x.h"
#include "nitro/fx/fx_cp.h"
#include "nitro/gx/g3imm_light.h"
#include "nitro/fx/fx_trig.h"
#include "math/CalcLib.h"
#include "nitro/mi/memory.h"
#include "math/MtxStack.h"
#include "sound_data.h"
#include "mg_banner_ids.h"

/* Behavior's state (mState): count-in, rolling, goal reached, goal end delay, melting, over */
#define SNOWBALL_COUNT_IN 0
#define SNOWBALL_ROLLING  1
#define SNOWBALL_GOAL     2
#define SNOWBALL_GOAL_END 3
#define SNOWBALL_MELT     4
#define SNOWBALL_OVER     5

/* mBits[].driftState: indices into sSnowballBitAStateTable and sSnowballBitBStateTable,
   which have the same four rows. */
#define BIT_DRIFT_PAUSE 0
#define BIT_DRIFT_RIGHT 1
#define BIT_DRIFT_LEFT  2
#define BIT_DRIFT_STOP  3


/* Indices into sSnowballBitStateTable, named after the state each row runs. */
#define BIT_FALL_START     0
#define BIT_FALL_SPEED_UP  1
#define BIT_FALL_SLOW_DOWN 2

/* Frames in n seconds: the minigame ticks at 60 Hz. */
#define SNOWBALL_SEC(n) ((n) * 60)

/* The course: SNOWBALL_NUM_LANES tile columns of 16-pixel tiles; world positions are fx32
   pixels, y growing downward. A tile is described by its in-tile pixel position
   (x & SNOWBALL_TILE_MASK, y & SNOWBALL_TILE_MASK) and the sums and differences of the two. */
#define SNOWBALL_TILE_SIZE     16   /* pixels per course tile */
#define SNOWBALL_TILE_MASK     0xf  /* pixel position inside a tile */
#define SNOWBALL_TILE_HALF     8    /* half a tile: the right-half bit, and the corner cut */
#define SNOWBALL_TILE_FAR      0x18 /* x + y from which the bottom-right corner starts */
#define SNOWBALL_LANE_STRIDE   0x5c0 /* bytes between lanes of mTileMap: SNOWBALL_MAX_ROWS u16s */
#define SNOWBALL_ROWS_NORMAL   0x178 /* course rows of the normal variant */
#define SNOWBALL_ROWS_ALT      0x2e0 /* course rows of the alternate variant */
#define SNOWBALL_START_MARGIN  0x40  /* the ball starts this many pixels above the last row */
#define SNOWBALL_GOAL_Y        0x190 /* course y of the finish, 25 tiles from the top */
#define SNOWBALL_TIME_NORMAL   SNOWBALL_SEC(20)
#define SNOWBALL_TIME_ALT      SNOWBALL_SEC(40)

/* mTileMap values. The walls are solid on the part of the tile that the name says: the full
   tile, the left or right half, or all but / only a corner (BR bottom-right, TL top-left, ...). */
#define SNOWBALL_TILE_EMPTY         0
#define SNOWBALL_TILE_WALL          1
#define SNOWBALL_TILE_WALL_LEFT     2
#define SNOWBALL_TILE_WALL_NOT_BR   3
#define SNOWBALL_TILE_WALL_TL       4
#define SNOWBALL_TILE_WALL_NOT_TR   5
#define SNOWBALL_TILE_WALL_BL       6
#define SNOWBALL_TILE_WALL_RIGHT    7
#define SNOWBALL_TILE_WALL_TR       8
#define SNOWBALL_TILE_WALL_NOT_BL   9
#define SNOWBALL_TILE_WALL_BR       10
#define SNOWBALL_TILE_WALL_NOT_TL   11
#define SNOWBALL_TILE_BREAKABLE     12 /* BuildCourse puts a mArray1 slot on it */
/* the two goal rows: the empty, left-wall and right-wall tiles recoloured */
#define SNOWBALL_TILE_GOAL_EMPTY      13
#define SNOWBALL_TILE_GOAL_WALL_LEFT  14
#define SNOWBALL_TILE_GOAL_WALL_RIGHT 15
/* water: the wall shapes again, 15 higher, plus two more half-tile ones */
#define SNOWBALL_TILE_WATER         0x10
#define SNOWBALL_TILE_WATER_LEFT    0x11
#define SNOWBALL_TILE_WATER_NOT_BR  0x12
#define SNOWBALL_TILE_WATER_TL      0x13
#define SNOWBALL_TILE_WATER_NOT_TR  0x14
#define SNOWBALL_TILE_WATER_BL      0x15
#define SNOWBALL_TILE_WATER_RIGHT   0x16
#define SNOWBALL_TILE_WATER_TR      0x17
#define SNOWBALL_TILE_WATER_NOT_BL  0x18
#define SNOWBALL_TILE_WATER_BR      0x19
#define SNOWBALL_TILE_WATER_NOT_TL  0x1a
#define SNOWBALL_TILE_WATER_LEFT_B  0x1b
#define SNOWBALL_TILE_WATER_RIGHT_B 0x1c
/* decoration tiles that BuildCourse lays over solid ones: DECOR_FIRST .. + SNOWBALL_NUM_DECOR - 1 */
#define SNOWBALL_TILE_DECOR_FIRST   0x1d
#define SNOWBALL_NUM_DECOR          4

/* BuildCourse: what a wall edge does on a row (SNOWBALL_EDGE_*), the corridor's limits, the
   obstacle placement. */
#define SNOWBALL_EDGE_HOLD 0
#define SNOWBALL_EDGE_IN   1 /* pull the edge in: the corridor narrows */
#define SNOWBALL_EDGE_OUT  2 /* push the edge out: the corridor widens */
#define SNOWBALL_NUM_EDGE_KINDS 3
#define SNOWBALL_START_LEFT    2    /* first row's corridor */
#define SNOWBALL_START_RIGHT   0xd
#define SNOWBALL_MIN_WIDTH     0xa  /* narrowest corridor, normal variant */
#define SNOWBALL_MAX_WIDTH     0xd  /* widest corridor, normal variant */
#define SNOWBALL_EDGE_MARGIN   7    /* lanes kept free at each wall, normal variant */
#define SNOWBALL_MIN_WIDTH_ALT 0xb
#define SNOWBALL_MAX_WIDTH_ALT 0xe
#define SNOWBALL_EDGE_MARGIN_ALT 6
#define SNOWBALL_PLAIN_ROWS    8    /* bottom rows without edge movement */
#define SNOWBALL_GOAL_CLEAR    0x11 /* rows below the finish kept free of obstacles */
#define SNOWBALL_FIRST_COOLDOWN 0x12 /* rows before the first obstacle */
#define SNOWBALL_OBSTACLE_GAP  0x10 /* rows between obstacles */
#define SNOWBALL_WIDE_CORRIDOR 0xd  /* width from which an obstacle may take any lane */
#define SNOWBALL_MEDIUM_CORRIDOR 0xa /* width from which an obstacle takes a side lane */
#define SNOWBALL_OBSTACLE_INSET 2   /* an obstacle's lane is this far from the wall */
#define SNOWBALL_ODDS_ALT      8    /* 1 in n rows gets an obstacle, alternate variant */
#define SNOWBALL_ODDS          16   /* the same, normal variant */
#define SNOWBALL_PROP_ODDS     16   /* 1 in n solid tiles is decorated or gets a prop */
#define SNOWBALL_PROP_PLACE    4    /* the roll that places a mArray2 prop */
#define SNOWBALL_PROP_PLAIN_A  0    /* mArray2Kind values: three share one sprite */
#define SNOWBALL_PROP_PLAIN_B  1
#define SNOWBALL_PROP_PLAIN_C  2
#define SNOWBALL_PROP_SIDE     3    /* the side-facing sprite */
#define SNOWBALL_NUM_PROP_KINDS 4

/* The ball. Radii are fx32 pixels. */
#define SNOWBALL_SIZE_MIN      FX32_CONST(4)
#define SNOWBALL_SIZE_MAX      FX32_CONST(55)
#define SNOWBALL_SIZE_SMALL    FX32_CONST(16) /* below: the small roll sound */
#define SNOWBALL_SIZE_MEDIUM   FX32_CONST(32) /* below: the medium one */
#define SNOWBALL_GROW_DIV      128   /* downhill distance per unit of growth */
#define SNOWBALL_ROLL_RATE     0x2710 /* roll angle per unit of speed / size */
#define SNOWBALL_ROLL_MIN_SPEED 0x10 /* below this speed the ball does not roll */
#define SNOWBALL_RAND_MASK     0x7fff /* the random generator's usable bits */
#define SNOWBALL_BREAKABLE_RADIUS_SQ FX32_CONST(16 * 16) /* a breakable is hit within 16 (8 vertically) */
#define SNOWBALL_PUSH_STEP     FX32_CONST(0.5) /* length of a probe's push-out */
#define SNOWBALL_BOUNCE_BREAKABLE FX32_CONST(1.5) /* velocity reflection factors */
#define SNOWBALL_BOUNCE_WALL      FX32_CONST(1.125)
#define SNOWBALL_MAX_PASSES    33    /* ring re-fires per tick, plus one */
#define SNOWBALL_BUOYANCY      FX32_ONE /* water probes push up this much */
#define SNOWBALL_CAMERA_ANGLE_IDX 64 /* camera distance = 192 / sin(this index of 4096 per turn) */
#define SNOWBALL_STEER_DIV     296   /* stylus travel per unit of steering */
#define SNOWBALL_BRAKE         0x80  /* speed lost per tick near the finish */
#define SNOWBALL_GOAL_MARGIN   FX32_CONST(16) /* the ball's top passes the finish by this much */
#define SNOWBALL_MELT_STEP     FX32_ONE /* radius lost per tick while melting */

/* Hit particles: rate = (radius - SNOWBALL_SIZE_MIN) * mul / div + base, per effect field. */
#define SNOWBALL_HIT_DIV          60
#define SNOWBALL_HIT_TENTHS       10
#define SNOWBALL_HIT_A_WORD44_MUL 11
#define SNOWBALL_HIT_A_WORD44_BASE 0x3000
#define SNOWBALL_HIT_A_PARAM_MUL  36
#define SNOWBALL_HIT_A_PARAM_BASE 0x1333
#define SNOWBALL_HIT_A_VEL_MUL    26
#define SNOWBALL_HIT_A_VEL_BASE   0x1666
#define SNOWBALL_HIT_A_SCALE_MUL  8
#define SNOWBALL_HIT_A_SCALE_BASE 0x666
#define SNOWBALL_HIT_B_PARAM_MUL  62
#define SNOWBALL_HIT_B_PARAM_BASE 0x1ccc
#define SNOWBALL_HIT_B_SCALE_MUL  45
#define SNOWBALL_HIT_B_SCALE_BASE 0x1800
/* the melt-away burst's fixed values */
#define SNOWBALL_PTCL_WORD44_OFF  0x44 /* byte offset of Particle::System's unnamed word */
#define SNOWBALL_MELT_WORD44      0xffff8222
#define SNOWBALL_MELT_A_PARAM     0x2e14
#define SNOWBALL_MELT_A_VEL       0x29cf
#define SNOWBALL_MELT_A_SCALE     0xc5f
#define SNOWBALL_MELT_B_PARAM     0x4b17
#define SNOWBALL_MELT_B_SCALE     0x3999

/* Screen layout: the lower screen shows the course SNOWBALL_SCREEN_DY pixels further down
   (0xc0 + 0x50, the top screen's Mg_SetTopScreenYOffset). */
#define SNOWBALL_SCREEN_DY       0x110
#define SNOWBALL_TOP_YOFFSET     0x50
#define SNOWBALL_BG2_X_SECOND    0x100 /* x scroll showing BG2's second 256-pixel half */
#define SNOWBALL_CENTER_X        0x80
#define SNOWBALL_CENTER_Y        0x60
#define SNOWBALL_CHAR_OFFSET     0x4000 /* where the course tiles go in the BG2 char block */
#define SNOWBALL_PLTT_SIZE       0x100
#define SNOWBALL_BG_PLTT_OFFSET  0x100
#define SNOWBALL_BG2_PRIORITY    2
#define SNOWBALL_BG3_PRIORITY    3
#define SNOWBALL_FOG_SLOPE       2
#define SNOWBALL_FOG_OFFSET      0x1000
#define SNOWBALL_LAYER_FRONT     1 /* Mg_RenderSpriteBoth's last argument: draw layer */
#define SNOWBALL_LAYER_MID       2
#define SNOWBALL_METER_X         240
#define SNOWBALL_METER_TOP       34
#define SNOWBALL_METER_SPAN      0x7c
#define SNOWBALL_METER_FRAME_Y   96
#define SNOWBALL_ANIM_FRAMES     0x20 /* mAnimCounter's wrap */
#define SNOWBALL_BREAK_FRAMES    8    /* frames of the breakable's animation */
/* BG2 screen blocks: 32 x 32 u16 entries, the second block 0x800 bytes after the first */
#define SNOWBALL_BG_ROW_ENTRIES  0x20
#define SNOWBALL_BG_ROW_BYTES    0x40
#define SNOWBALL_BG_ENTRY_BYTES  2 /* MI_CpuFill16 size of one entry */
#define SNOWBALL_BG_TILE_ENTRIES 2 /* entries across one course tile */
#define SNOWBALL_BG_BLOCK2       0x800
#define SNOWBALL_BG_B2_RIGHT     (SNOWBALL_BG_BLOCK2 + 2)
#define SNOWBALL_BG_B2_BELOW     (SNOWBALL_BG_BLOCK2 + SNOWBALL_BG_ROW_BYTES)
#define SNOWBALL_BG_B2_BELOW_RIGHT (SNOWBALL_BG_BLOCK2 + SNOWBALL_BG_ROW_BYTES + 2)

/* Timer and count-in, in frames. */
#define SNOWBALL_COUNTIN_TOTAL   (SNOWBALL_SEC(SNOWBALL_COUNTIN_SECS) + 1)
#define SNOWBALL_COUNTIN_SECS    4  /* the count-in runs 4 s: numbers 3, 2, 1, then the banner */
#define SNOWBALL_BEEP_A          SNOWBALL_SEC(SNOWBALL_COUNTIN_SECS)  /* count-in beeps at these frames left */
#define SNOWBALL_BEEP_B          SNOWBALL_SEC(3)
#define SNOWBALL_BEEP_C          SNOWBALL_SEC(2)
#define SNOWBALL_QUICK_TICK_TIME SNOWBALL_SEC(3) /* below this much time left the timer ticks every quarter second */
#define SNOWBALL_END_DELAY       SNOWBALL_SEC(3) /* frames the finish waits for a stylus tap */
#define SNOWBALL_NUMBER_ARG      0x800 /* Mg_DrawNumberRotated's sixth argument, 0x800 in every minigame */
#define SNOWBALL_REDRAW_MARGIN   2  /* tile rows redrawn above the visible window */
#define SNOWBALL_CAP_WIDTH       2  /* tiles of a wall's end cap */
#define SNOWBALL_NUM_SIDES       2  /* a coin flip: left or right */
#define SNOWBALL_COUNT_MAX_NUM   3 /* the largest number the count-in shows */
#define SNOWBALL_TIMER_Y         0xc    /* resting y of the timer */
#define SNOWBALL_TIMER_SLIDE     0x110  /* distance it slides in from above */
#define SNOWBALL_TIMER_SLIDE_FRAMES 30
#define SNOWBALL_TIMER_SHOWN     SNOWBALL_SEC(10) /* the timer is fully in at this time left */
#define SNOWBALL_TIMER_X_SECS    0x84
#define SNOWBALL_TIMER_X_TENTHS  0x9c
#define SNOWBALL_TIMER_X_HUNDREDTHS 0xac
#define SNOWBALL_TIMER_TEXT_A    3  /* sSnowballTextSpritesByLanguage entries and x */
#define SNOWBALL_TIMER_TEXT_A_X  92
#define SNOWBALL_TIMER_TEXT_B    7
#define SNOWBALL_TIMER_TEXT_B_X  144
#define SNOWBALL_CENTISECS       100

/* mBits */
#define SNOWBALL_BIT_X_COLUMNS   32    /* a bit spawns in one of 32 columns of 8 pixels */
#define SNOWBALL_BIT_RESPAWN_Y   0xc8  /* below this screen y a bit respawns above the view */
#define SNOWBALL_BIT_INIT_ROWS   0x18  /* initial vertical spread, in 8-pixel rows */
#define SNOWBALL_BIT_NUM_SPRITES 5
#define SNOWBALL_BIT_KIND_ROLL   8     /* 1 in 8 bits is kind B... */
#define SNOWBALL_BIT_KIND_B_ROLL 5     /* ...the one this roll picks */
#define SNOWBALL_BIT_FALL_MIN    0x100 /* vy the slow-down state settles at */
#define SNOWBALL_BIT_FALL_STEP   0x10
#define SNOWBALL_BIT_FALL_BASE   0x300
#define SNOWBALL_BIT_FALL_SPREAD 16
#define SNOWBALL_BIT_TIME_SPREAD 32
#define SNOWBALL_BIT_TIME_BASE   32
#define SNOWBALL_BIT_A_STEP      8
#define SNOWBALL_BIT_A_MAX_VX    0x300
#define SNOWBALL_BIT_A_HOLD      0x10
#define SNOWBALL_BIT_A_DRIFT_SPREAD 0x40
#define SNOWBALL_BIT_A_DRIFT_BASE   0x60
#define SNOWBALL_BIT_B_STEP      0x20
#define SNOWBALL_BIT_B_MAX_VX    0x400
#define SNOWBALL_BIT_B_VY_SPREAD 32
#define SNOWBALL_BIT_B_VY_BASE   0x600
#define SNOWBALL_BIT_B_HOLD      16
#define SNOWBALL_BIT_B_DRIFT_SPREAD 0x30
#define SNOWBALL_BIT_B_DRIFT_BASE   0x30
#define SNOWBALL_BIT_NUM_RESUME  2
#define SNOWBALL_BIT_SPRITE_B_SPREAD 4 /* sprite B is sprite A plus 1 .. 4, wrapped */
#define SNOWBALL_BYTE_MASK       0xff
#define SNOWBALL_DIGIT_BASE      10


/* Declarations the recovered sources need that no project header supplies.
 * Each one was checked against include/*.h first; these are the residue. */

/* Byte offset of a dScMgSnowball_c member, for the sites that must keep
   `pointer + constant` arithmetic because every member spelling moved bytes. */
#define SNOW_OFF(m) ((int)&((dScMgSnowball_c *)0)->m)

extern "C" {
extern void RenderOamBothScreens(void *a, int b, int c, int d, int e, Matrix2x2 *f);
extern OamAttr *sSnowballBitSprites[];
extern void PlayBank2AtScreenX(int a, int b);
extern union Matrix4x3 gScratchMtx;
extern const unsigned char sSnowballBitBResumeStates[4] = {1, 2, 0, 0};
extern const unsigned char sSnowballBitAResumeStates[4] = {1, 2, 0, 0};
extern const int sSnowballBitKinds[2] = {1, 2};
extern const u16 sSnowballCourseTiles[33][4] = {
    {0xf200, 0xf200, 0xf200, 0xf200}, {0xf3c0, 0xf3c1, 0xf3e0, 0xf3e1},
    {0xf3c3, 0xf3c4, 0xf3e3, 0xf3e4}, {0xf363, 0xf364, 0xf383, 0xf384},
    {0xf366, 0xf367, 0xf386, 0xf387}, {0xf303, 0xf304, 0xf323, 0xf324},
    {0xf306, 0xf307, 0xf326, 0xf327}, {0xf3cc, 0xf3cd, 0xf3ec, 0xf3ed},
    {0xf369, 0xf36a, 0xf389, 0xf38a}, {0xf36c, 0xf36d, 0xf38c, 0xf38d},
    {0xf309, 0xf30a, 0xf329, 0xf32a}, {0xf30c, 0xf30d, 0xf32c, 0xf32d},
    {0xf3c6, 0xf3c7, 0xf3e6, 0xf3e7}, {0xf38e, 0xf38f, 0xf3ae, 0xf3af},
    {0xf30f, 0xf310, 0xf32f, 0xf330}, {0xf312, 0xf313, 0xf332, 0xf333},
    {0xf3d2, 0xf3d3, 0xf3f2, 0xf3f3}, {0xf3d5, 0xf3d6, 0xf3f5, 0xf3f6},
    {0xf375, 0xf376, 0xf395, 0xf396}, {0xf378, 0xf379, 0xf398, 0xf399},
    {0xf315, 0xf316, 0xf335, 0xf336}, {0xf318, 0xf319, 0xf338, 0xf339},
    {0xf3de, 0xf3df, 0xf3fe, 0xf3ff}, {0xf37b, 0xf37c, 0xf39b, 0xf39c},
    {0xf37e, 0xf37f, 0xf39e, 0xf39f}, {0xf31b, 0xf31c, 0xf33b, 0xf33c},
    {0xf31e, 0xf31f, 0xf33e, 0xf33f}, {0xf3d5, 0xf38f, 0xf3f5, 0xf3af},
    {0xf38e, 0xf3df, 0xf3ae, 0xf3ff}, {0xf240, 0xf241, 0xf260, 0xf261},
    {0xf243, 0xf244, 0xf263, 0xf264}, {0xf2a0, 0xf2a1, 0xf2c0, 0xf2c1},
    {0xf2a3, 0xf2a4, 0xf2c3, 0xf2c4},
};

/* A random integer in [0, n): the generator's top 15 bits, scaled. */
static inline u32 MgRandom(u32 n) {
    return (((u32)RandomIntInternal(&gMinigameRng.value) >> 16) & SNOWBALL_RAND_MASK) * n >> 15;
}
extern void DrawOamSprite(OamAttr *attr, int x, int y, struct Matrix2x2 *mtx);
extern void Mg_SetTopScreenYOffset(int);
extern void SetBg2Offset(int, int);
extern void SetBg3Offset(int, int);
extern void SetSubBg2Offset(int, int);
extern void SetSubBg3Offset(int, int);
extern Quaternion gIdentityQuaternion; /* identity */
void Mg_RenderSpriteBoth(OamAttr *a0, int a1, int a2, int a3, int a4);
void Mg_DrawNumberRotated(int a1, int a2, int a3, int a4, int a5, int a6, u16 a7);
s32 GetGameLanguage(void);
void FreeGfxSlotsById(int arg);
extern void Ov004_Deallocate(void *p);
u32 LoadCompressedFileAt(int fileID, void *target);
void *Ov004_LoadFileByPath(void *p);
void DecompressLZ16(void *src, void *dst);
extern int gFrameStep;
extern u8 gMainScreenLayers;
extern u8 gSubScreenLayers;
/* Where two recovered declarations disagreed, the more precise one is
  * kept. */
}

/* Empty: every call in the ROM's body is compiler-generated. The members go
   in reverse declaration order -- __cxa_vec_cleanup on mSprays (with
   SnowSpray's destructor), mArray2 and mArray1 (with Vector2's,
   Vector2::~Vector2), then ~dExtSimpleModel_c on mModel -- and the rest
   is the inlined dScMgSingle3DBase_c destructor. */
dScMgSnowball_c::~dScMgSnowball_c() {}

/* The deleting destructor (D0) has no source of its own: the compiler emits
   it from the definition above. */

/* SnowSpray's empty inline destructor (dScMgSnowball_c.h), emitted here. */

void dScMgSnowball_c::SnowSpray_DrawAll() {
    int i;
    for (i = 0; i < SNOWBALL_NUM_SPRAYS; i++) {
        if (mSprays[i].active != 0) {
            RenderOamBothScreens(sSnowballBitSprites[mSprays[i].sprite], mSprays[i].pos.x >> 12,
                                 ((mSprays[i].pos.y - mSprays[i].pos.z - mScroll.y) >> 12) - SNOWBALL_SCREEN_DY,
                                 -1, 0, 0);
        }
    }
}

void dScMgSnowball_c::SnowSpray_UpdateAll() {
    int i;
    for (i = 0; i < SNOWBALL_NUM_SPRAYS; i++) {
        if (mSprays[i].active) {
            if (mSprays[i].life > 0) {
                mSprays[i].life--;
                if (mSprays[i].life <= 0) {
                    mSprays[i].active = 0;
                    return;
                }
            }
            mSprays[i].vel.z -= FX32_CONST(0.125);
            VEC_Add(&mSprays[i].pos, &mSprays[i].vel, &mSprays[i].pos);
            if (mSprays[i].vel.z < 0 && mSprays[i].pos.z < 0) {
                mSprays[i].active = 0;
                return;
            }
        }
    }
}

void dScMgSnowball_c::SnowSpray_ClearAll() {
    int i;
    for (i = 0; i < SNOWBALL_NUM_SPRAYS; i++) {
        mSprays[i].pos.x = 0;
        mSprays[i].pos.y = 0;
        mSprays[i].pos.z = 0;
        mSprays[i].vel.x = 0;
        mSprays[i].vel.y = 0;
        mSprays[i].vel.z = 0;
        mSprays[i].life = 0;
        mSprays[i].active = 0;
        mSprays[i].sprite = 0;
    }
}

int dScMgSnowball_c::IsInWater(int *point) {
    int x = point[0];
    int y;
    int pixelX;
    int pixelY;
    int lane;
    int courseRow;
    unsigned int tile;
    int diagonalSum;
    int diagonalDifference;

    if (x < 0) {
        return 1;
    }
    if (x >= FX32_CONST(256)) {
        return 1;
    }

    y = point[1];
    if (y < 0) {
        return 0;
    }
    if (y >= (mScrollLimit << 16)) {
        return 0;
    }
    if (y >= (mScroll.y + FX32_CONST(464))) {
        return 0;
    }

    pixelX = x >> 12;
    pixelY = y >> 12;
    lane = pixelX / SNOWBALL_TILE_SIZE;
    courseRow = pixelY / SNOWBALL_TILE_SIZE;
    tile = mTileMap[lane][courseRow];
    diagonalSum = (pixelX & SNOWBALL_TILE_MASK) + (pixelY & SNOWBALL_TILE_MASK);
    diagonalDifference = (pixelX & SNOWBALL_TILE_MASK) - (pixelY & SNOWBALL_TILE_MASK);

    switch (tile) {
    case SNOWBALL_TILE_EMPTY:
    case SNOWBALL_TILE_GOAL_EMPTY:
        return 0;
    case SNOWBALL_TILE_WATER:
        return 1;
    case SNOWBALL_TILE_WATER_LEFT:
    case SNOWBALL_TILE_WATER_LEFT_B:
        return (pixelX & SNOWBALL_TILE_HALF) == 0;
    case SNOWBALL_TILE_WATER_NOT_BR:
        return diagonalSum < SNOWBALL_TILE_FAR;
    case SNOWBALL_TILE_WATER_TL:
        return diagonalSum < SNOWBALL_TILE_HALF;
    case SNOWBALL_TILE_WATER_NOT_TR:
        return diagonalDifference < SNOWBALL_TILE_HALF;
    case SNOWBALL_TILE_WATER_BL:
        return diagonalDifference < -SNOWBALL_TILE_HALF;
    case SNOWBALL_TILE_WATER_RIGHT:
    case SNOWBALL_TILE_WATER_RIGHT_B:
        return (pixelX & SNOWBALL_TILE_HALF) != 0;
    case SNOWBALL_TILE_WATER_TR:
        return diagonalDifference >= SNOWBALL_TILE_HALF;
    case SNOWBALL_TILE_WATER_NOT_BL:
        return diagonalDifference >= -SNOWBALL_TILE_HALF;
    case SNOWBALL_TILE_WATER_BR:
        return diagonalSum >= SNOWBALL_TILE_FAR;
    case SNOWBALL_TILE_WATER_NOT_TL:
        return diagonalSum >= SNOWBALL_TILE_HALF;
    case SNOWBALL_TILE_BREAKABLE:
        return 0;
    default:
    case SNOWBALL_TILE_WALL:
    case SNOWBALL_TILE_WALL_LEFT:
    case SNOWBALL_TILE_WALL_NOT_BR:
    case SNOWBALL_TILE_WALL_TL:
    case SNOWBALL_TILE_WALL_NOT_TR:
    case SNOWBALL_TILE_WALL_BL:
    case SNOWBALL_TILE_WALL_RIGHT:
    case SNOWBALL_TILE_WALL_TR:
    case SNOWBALL_TILE_WALL_NOT_BL:
    case SNOWBALL_TILE_WALL_BR:
    case SNOWBALL_TILE_WALL_NOT_TL:
    case SNOWBALL_TILE_GOAL_WALL_LEFT:
    case SNOWBALL_TILE_GOAL_WALL_RIGHT:
        return 0;
    }
}

int dScMgSnowball_c::HitsBreakable(int *point) {
    int i;
    for (i = 0; i < SNOWBALL_NUM_BREAKABLES; i++) {
        if (mArray1Active[i] == 1) {
            int dx, dy;
            if (point[0] >= mArray1[i].x + FX32_CONST(16))
                continue;
            if (point[0] < mArray1[i].x - FX32_CONST(16))
                continue;
            if (point[1] >= mArray1[i].y + FX32_CONST(8))
                continue;
            if (point[1] < mArray1[i].y - FX32_CONST(8))
                continue;
            dy = mArray1[i].y - point[1];
            dx = mArray1[i].x - point[0];
            if (FX_MUL(dx, dx) + FX_MUL(dy, dy) / 4 > SNOWBALL_BREAKABLE_RADIUS_SQ)
                continue;
            mArray1Hit[i] = 1;
            if (mArray1Kind[i] == 1) {
                mSoundPending = 1;
                mHitSound.x = mArray1[i].x;
                mHitSound.y = mArray1[i].y;
            }
            return 1;
        }
    }
    return 0;
}

// kept: the ROM recomputes x >> 12 and courseY >> 12 after the tile lookup; with
// CSE on they are reused and the function is 0x288. A tile-lookup inline helper,
// u16/unsigned casts or % 16 on the locals, and reading point[0] directly do not
// break the reuse. Re-measured (#821, 2026-11-16): a ternary tile-row pick 0x264,
// the two lookup branches swapped 0x288, x / 0x10000 0x1e0, the else branch
// re-reading point[] 0x288. Re-measured (#821 r43), all 0x288: x and courseY
// shifted in place after the lookup (`x >>= 12`), the lookup reading point[0],
// x re-read from point[0] after the lookup, and x/courseY declared long.
/* Kept (#821 r79): localX/localY taken before the tile lookup, the bit-8 tests on localX, and a
   column pointer for the lookup are 0x230, 0x288 (not identical) and 0x270 against 0x28c. */
#pragma opt_common_subs off
int dScMgSnowball_c::HitsWall(int *point) {
    int courseY = point[1];
    int x;
    unsigned short tile;
    int diagonalSum, diagonalDifference, localX, localY;

    if (courseY < -FX32_CONST(32))
        return 1;
    if (courseY >= mScrollLimit << 16)
        return 1;
    if (courseY >= mScroll.y + FX32_CONST(464))
        return 1;
    x = point[0];
    if (x < 0)
        return 1;
    if (x >= FX32_CONST(256))
        return 1;
    if (courseY < 0)
        tile = mTileMap[(x >> 12) / SNOWBALL_TILE_SIZE][0];
    else
        tile = mTileMap[(x >> 12) / SNOWBALL_TILE_SIZE][(courseY >> 12) / SNOWBALL_TILE_SIZE];
    localY = (courseY >> 12) & SNOWBALL_TILE_MASK;
    localX = (x >> 12) & SNOWBALL_TILE_MASK;
    diagonalSum = localX + localY;
    diagonalDifference = localX - localY;
    switch (tile) {
    case SNOWBALL_TILE_EMPTY:
    case SNOWBALL_TILE_GOAL_EMPTY:
        return 0;
    case SNOWBALL_TILE_WALL:
        return 1;
    case SNOWBALL_TILE_WALL_LEFT:
    case SNOWBALL_TILE_GOAL_WALL_LEFT:
        return ((x >> 12) & SNOWBALL_TILE_HALF) == 0;
    case SNOWBALL_TILE_WALL_NOT_BR:
        return diagonalSum < SNOWBALL_TILE_FAR;
    case SNOWBALL_TILE_WALL_TL:
        return diagonalSum < SNOWBALL_TILE_HALF;
    case SNOWBALL_TILE_WALL_NOT_TR:
        return diagonalDifference < SNOWBALL_TILE_HALF;
    case SNOWBALL_TILE_WALL_BL:
        return diagonalDifference < -SNOWBALL_TILE_HALF;
    case SNOWBALL_TILE_WALL_RIGHT:
    case SNOWBALL_TILE_GOAL_WALL_RIGHT:
        return ((x >> 12) & SNOWBALL_TILE_HALF) != 0;
    case SNOWBALL_TILE_WALL_TR:
        return diagonalDifference >= SNOWBALL_TILE_HALF;
    case SNOWBALL_TILE_WALL_NOT_BL:
        return diagonalDifference >= -SNOWBALL_TILE_HALF;
    case SNOWBALL_TILE_WALL_BR:
        return diagonalSum >= SNOWBALL_TILE_FAR;
    case SNOWBALL_TILE_WALL_NOT_TL:
        return diagonalSum >= SNOWBALL_TILE_HALF;
    case SNOWBALL_TILE_BREAKABLE:
        return 0;
    default:
        return 0;
    }
}
#pragma opt_common_subs on

/* The collision ring.
 * Once a tick the snowball fires 32 probes around itself, one every 0x800 of
 * angle at the current ball radius. Each probe records three flags -- solid,
 * push-out, in-water -- and the whole ring is re-fired (up to 0x21 times)
 * while anything is still hit, pushing the ball out along the averaged normal
 * each pass. If nothing is hit and the ball started inside water, the water
 * probes instead add buoyancy to the velocity. A breakable hit shrinks the
 * ball, spawns the two 0xf1/0xf2 particle systems scaled by the new radius,
 * and fires the break sound; a fast non-breakable hit fires the bump sound.
 * The tail re-walks the push flags to build the separation vector and
 * reflects the velocity off it.
 *
 * Four spellings are load-bearing, all measured against the ROM on 2004/b56:
 *   - `hit` is a Vector2, whose empty destructor keeps it an
 *     8-byte aggregate in the frame (sample at sp+0x38, hit at sp+0x40, acc at
 *     sp+0x48). As two ints or an int[2] it is scalarised into spill words at
 *     sp+0x18/0x1c and every later slot shifts.
 *   - `part` is Vector3 for the same reason: as three ints or an int[3] the
 *     two Particle::System::New calls keep the scaled coordinates in
 *     callee-saved registers instead of storing them at sp+0x90 and reloading
 *     for the second call (-6 instructions).
 *   - the four Particle rate fields re-read self->mBallSize instead of caching
 *     `mBallSize - 0x4000` in a local: the ROM re-loads 0xba0 for each of the
 *     six assignments.
 *   - `sample[1] += self->mBallSize` (not `0 + mBallSize`): the ROM adds
 *     through the register that just stored the zero, so the add survives.
 * The nine zero/constant scalars before the ring are the ROM's own frame
 * words sp+0x14..0x34 in source order; folding any pair together drops a
 * store the cartridge makes. The push loop divides its own `k * 0x10000`
 * rather than carrying an angle accumulator, which is what stops mwccarm
 * strength-reducing the /32 into a second induction variable. */
void dScMgSnowball_c::UpdateSnowball() {
    int i;
    int k;
    int fastWallHit;
    int anyHit;
    int startedInWater;
    int resolvePass;
    int zNoHit;
    int zDry;
    int zOrigin;
    int pushDirX;
    int pushDirY;
    int floatDirX;
    int floatDirY;
    int zNotAllWater;
    s16 angle;
    int j;
    Vector2 sample;
    Vector2 hit;
    Vector2 response;
    Vector2 hitNormal;
    Vector2 waterNormal;
    Vector2 push;
    Vector2 rotPush;
    int startPoint[2];
    int wallProbe[2];
    int breakableProbe[2];
    int waterProbe[2];
    Vector3 part;
    int allWater;
    int len;
    Particle::System *sys;
    u32 id1;
    u32 id2;
    int headingComponent;
    int normalVelocity;
    int vx;
    int vy;

    i = 0;
    do {
        mProbeHit[i] = 0;
        mProbePush[i] = 0;
        mProbeWater[i] = 0;
        i = i + 1;
    } while (i < SNOWBALL_NUM_PROBES);
    fastWallHit = 0;
    mHitBreakable = 0;

    startPoint[0] = mPos.x;
    startPoint[1] = mPos.y;
    startedInWater = IsInWater(startPoint);

    resolvePass = 0;
    zDry = 0;
    pushDirX = 0;
    pushDirY = SNOWBALL_PUSH_STEP;
    zNotAllWater = 0;
    floatDirX = 0;
    floatDirY = SNOWBALL_BUOYANCY;
    zOrigin = 0;
    zNoHit = 0;
    do {
        anyHit = zNoHit;
        angle = zNoHit;
        for (j = zNoHit; j < SNOWBALL_NUM_PROBES; j++) {
            mProbeHit[j] = 0;
            sample.x = 0;
            sample.y = 0;
            sample.y += mBallSize;
            sample.Rotate(angle);
            sample.x += mPos.x;
            sample.y += mPos.y;
            wallProbe[0] = sample.x;
            wallProbe[1] = sample.y;
            if (HitsWall(wallProbe) != 0) {
                mProbeHit[j] = 1;
                mProbePush[j] = 1;
                anyHit = 1;
                if (mVel.Len() >= FX32_CONST(0.5))
                    fastWallHit = 1;
                hit.x = sample.x;
                hit.y = sample.y;
            } else {
                breakableProbe[0] = sample.x;
                breakableProbe[1] = sample.y;
                if (HitsBreakable(breakableProbe) != 0) {
                    mProbeHit[j] = 1;
                    anyHit = 1;
                    mProbePush[j] = 1;
                    mHitBreakable = 1;
                    hit.x = sample.x;
                    hit.y = sample.y;
                }
            }
            waterProbe[0] = sample.x;
            waterProbe[1] = sample.y;
            if (IsInWater(waterProbe) != 0)
                mProbeWater[j] = 1;
            else
                mProbeWater[j] = zDry;
            angle += DEG(11.25);
        }

        response.x = zOrigin;
        response.y = zOrigin;
        angle = zOrigin;
        if (anyHit != 0) {
            for (i = 0; i < SNOWBALL_NUM_PROBES; i++) {
                if (mProbeHit[i] == 1) {
                    hitNormal.x = pushDirX;
                    hitNormal.y = pushDirY;
                    hitNormal.Rotate(angle);
                    response.x += hitNormal.x;
                    response.y += hitNormal.y;
                }
                angle += DEG(11.25);
            }
            response.Normalize();
            if (mVel.Len() < FX32_CONST(0.5))
                response.Scale(mVel.Len());
            else
                response.Scale(pushDirY);
            mPos.x -= response.x;
            mPos.y -= response.y;
        } else if (startedInWater == 1) {
            allWater = 1;
            for (i = 0; i < SNOWBALL_NUM_PROBES; i++) {
                if (mProbeWater[i] == 1) {
                    waterNormal.x = floatDirX;
                    waterNormal.y = floatDirY;
                    waterNormal.Rotate(angle);
                    response.x += waterNormal.x;
                    response.y += waterNormal.y;
                } else {
                    allWater = zNotAllWater;
                }
                angle += DEG(11.25);
            }
            response.Normalize();
            mVel.x += response.x;
            mVel.y += response.y;
            if (allWater == 1)
                mAllWater = 1;
        }
        resolvePass = resolvePass + 1;
    } while (anyHit == 1 && resolvePass < SNOWBALL_MAX_PASSES);

    if (mHitBreakable == 1) {
        len = mVel.Len();
        mBallSize -= len;
        if (mBallSize < SNOWBALL_SIZE_MIN)
            mBallSize = SNOWBALL_SIZE_MIN;
        if (len >= SNOWBALL_PUSH_STEP) {
            int pz = mBallSize;
            int py = (mScroll.y - hit.y) + FX32_CONST(272);
            int px = hit.x - FX32_CONST(128);
            part.x = px;
            part.y = py;
            part.z = pz;
            id1 = Particle::System::New(0, kPtclMgSnowballHitA, part.x * 8, part.y * 8, part.z * 8,
                                        0, 0);
            id2 = Particle::System::New(0, kPtclMgSnowballHitB, part.x * 8, part.y * 8, part.z * 8,
                                        0, 0);
            sys = Particle::System::FromUniqueID(id1);
            if (sys != 0) {
                /* 0x44 lies in Particle::System's unnamed pad_042. */
                ((int *)sys)[SNOWBALL_PTCL_WORD44_OFF / 4] = (s16)((mBallSize - SNOWBALL_SIZE_MIN) * SNOWBALL_HIT_A_WORD44_MUL / SNOWBALL_HIT_DIV + SNOWBALL_HIT_A_WORD44_BASE);
                sys->callbackParam = (s16)((mBallSize - SNOWBALL_SIZE_MIN) * SNOWBALL_HIT_A_PARAM_MUL / SNOWBALL_HIT_TENTHS / SNOWBALL_HIT_DIV + SNOWBALL_HIT_A_PARAM_BASE);
                sys->callbackVelocity = (s16)((mBallSize - SNOWBALL_SIZE_MIN) * SNOWBALL_HIT_A_VEL_MUL / SNOWBALL_HIT_TENTHS / SNOWBALL_HIT_DIV + SNOWBALL_HIT_A_VEL_BASE);
                sys->callbackScale = (s16)((mBallSize - SNOWBALL_SIZE_MIN) * SNOWBALL_HIT_A_SCALE_MUL / SNOWBALL_HIT_TENTHS / SNOWBALL_HIT_DIV + SNOWBALL_HIT_A_SCALE_BASE);
            }
            sys = Particle::System::FromUniqueID(id2);
            if (sys != 0) {
                sys->callbackParam = (s16)((mBallSize - SNOWBALL_SIZE_MIN) * SNOWBALL_HIT_B_PARAM_MUL / SNOWBALL_HIT_TENTHS / SNOWBALL_HIT_DIV + SNOWBALL_HIT_B_PARAM_BASE);
                sys->callbackScale = (s16)((mBallSize - SNOWBALL_SIZE_MIN) * SNOWBALL_HIT_B_SCALE_MUL / SNOWBALL_HIT_TENTHS / SNOWBALL_HIT_DIV + SNOWBALL_HIT_B_SCALE_BASE);
            }
            if (mState == SNOWBALL_ROLLING) {
                PlayBank2AtScreenX(NCS_SE_MGM_SB_CRASH, hit.x);
                if (mSoundPending == 1) {
                    PlayBank2AtScreenX(NCS_SE_MGM_SB_PENGUIN, mHitSound.x);
                    mSoundPending = 0;
                }
            }
        }
    } else if (fastWallHit == 1 && mState == SNOWBALL_ROLLING) {
        PlayBank2AtScreenX(NCS_SE_MGM_SB_COL, hit.x);
    }

    k = 0;
    mSoundPending = 0;
    push.x = 0;
    push.y = 0;
    do {
        if (mProbePush[k] == 1) {
            rotPush.x = 0;
            rotPush.y = FX32_ONE;
            rotPush.Rotate(k * 0x10000 / SNOWBALL_NUM_PROBES);
            push.x -= rotPush.x;
            push.y -= rotPush.y;
        }
        k = k + 1;
    } while (k < SNOWBALL_NUM_PROBES);

    if (push.x == 0 && push.y == 0)
        return;

    push.Normalize();
    normalVelocity = FX_MUL(mVel.x, push.x) + FX_MUL(mVel.y, push.y);
    if (mHitBreakable == 1) {
        normalVelocity = FX_MUL(normalVelocity, SNOWBALL_BOUNCE_BREAKABLE);
        mVel.x -= FX_MUL(normalVelocity, push.x);
        mVel.y -= FX_MUL(normalVelocity, push.y);
        headingComponent = FX_SinIdx((unsigned short)cstd::atan2(mVel.y, mVel.x) >> 4);
        vx = mVel.x;
        mVel.x = vx / 8 + FX_MUL(vx, headingComponent) / 4;
        vy = mVel.y;
        mVel.y = vy / 8 + FX_MUL(vy, headingComponent) / 4;
    } else {
        normalVelocity = FX_MUL(normalVelocity, SNOWBALL_BOUNCE_WALL);
        mVel.x -= FX_MUL(normalVelocity, push.x);
        mVel.y -= FX_MUL(normalVelocity, push.y);
    }
}

void dScMgSnowball_c::UpdateCamera() {
    int t = FX_Div(FX32_CONST(192), FX_SinCosTable_[SNOWBALL_CAMERA_ANGLE_IDX * 2]);
    Vector3 v;
    int x, y;
    if (mScreensSwapped == 0) {
        mCamera.mLookAt.x = 0;
        mCamera.mLookAt.y = FX32_CONST(208);
        mCamera.mLookAt.z = 0;
        mCamera.mPos.x = 0;
        mCamera.mPos.y = 0;
        mCamera.mPos.z = t;
        mCamera.mFovAngle = DEG(2.8125);
        Camera_UpdateMatrices(&mCamera);
    } else {
        mCamera.mLookAt.x = 0;
        mCamera.mLookAt.y = -FX32_CONST(96);
        mCamera.mLookAt.z = 0;
        mCamera.mPos.x = 0;
        mCamera.mPos.y = 0;
        mCamera.mPos.z = t;
        mCamera.mFovAngle = DEG(2.8125);
        Camera_UpdateMatrices(&mCamera);
    }
    y = mScroll.y - mPos.y + FX32_CONST(272);
    x = mPos.x - FX32_CONST(128);
    v.x = x;
    v.y = y;
    v.z = 0;
    Matrix4x3_FromTranslation(&gScratchMtx, v.x, v.y, v.z);
    Matrix4x3_ApplyInPlaceToRotationZ(&gScratchMtx, mHeadingAngle);
    Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, mRollAngle);
    Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, mAngleY);
    mModel.mat4x3 = gScratchMtx;
}

void dScMgSnowball_c::RedrawCourse() {
    int row = (mScroll.y >> 12) / SNOWBALL_TILE_SIZE - SNOWBALL_REDRAW_MARGIN;
    int i;
    if (row < 0)
        row = 0;
    for (i = 0; i < SNOWBALL_NUM_LANES; i++) {
        DrawCourseColumn(row, 1);
        row++;
    }
    row = ((mScroll.y >> 12) + SNOWBALL_SCREEN_DY) / SNOWBALL_TILE_SIZE - SNOWBALL_REDRAW_MARGIN;
    for (i = 0; i < SNOWBALL_NUM_LANES; i++) {
        if (row >= mScrollLimit)
            return;
        DrawCourseColumn(row, 0);
        row++;
    }
}

// kept: natural indexing (sSnowballCourseTiles[mTileMap[x][y]][k], scr + x * 2)
// with strength reduction on reproduces the size, the prologue and the whole
// flag == 1 loop, but colours the second loop as a register permutation
// (47 words: x/j/row/line/tiles/2 land in r4/r6/r7/r5/sb/r8 against the ROM
// r4/r8/sb/r7/r6/r5). Declaration order, block-scoped or per-branch locals,
// else-vs-return, `long line` and dead initialisers did not move it.
// Re-measured (#821 r43): mTileMap[i][col] with and without the `row` walk and
// `j`, 76 of 230 words off in every combination.
#pragma opt_strength_reduction off
/* BG2 tile-column writer.
 *
 * Copies one 16-row column of 2x2 BG tiles into the BG2 screen of both the
 * main and the sub engine. Each cell index comes from the u16 grid at
 * self+0x4f38 (row stride 0x5c0, column `col`); its four tiles are the four
 * u16 words of sSnowballCourseTiles[idx], written with MI_CpuFill16 (two
 * halfwords each) at screen offset ((col & 0xf) << 7) + 2*j, +2, +0x40,
 * +0x42. flag == 1 targets the first half of the screen block, anything else
 * the half at +0x800.
 *
 * Three spellings are load-bearing for the second loop's register colouring
 * (notes/mwccarm-codegen.md 6cd and the 6cu addendum): the two dead
 * assignments at the head of the first loop (`tile`, `row`), the dead
 * initialiser on `i`, and `off` declared as long rather than int. The sixteen
 * volatile u16 locals are the ROM's real stack traffic (each tile is stored
 * and reloaded around the screen-pointer call).
 */
void dScMgSnowball_c::DrawCourseColumn(int col, int flag) {
    /* Kept (#821 r73): row as (char *)&mTileMap[0][col] read through
       *(u16 *)row is 0x36c of 0x398; the ROM keeps row this-based. */
    char *scene = (char *)this;
    volatile u16 v0, v1, v2, v3, v4, v5, v6, v7;
    volatile u16 w0, w1, w2, w3, w4, w5, w6, w7;
    int n;
    int i = 0;
    u16 tile;
    char *row;
    int j;
    long off;
    int k842;
    int masked;
    u32 idx;
    u16 *scr;

    if (flag == 1) {
        masked = col & SNOWBALL_TILE_MASK;
        tile = sSnowballCourseTiles[0][3];
        row = scene;
        i = 0;
        j = i;
        row = scene + (col << 1);
        off = masked << 7;
        n = SNOWBALL_BG_ENTRY_BYTES;
        /* every member spelling of these mTileMap reads shrinks the function,
           so they keep the `row + offset` arithmetic, named through SNOW_OFF.
           Re-measured 2026-11-16 (ROM 0x398), all sixteen reads in both
           loops: mTileMap[i][col] 0x388; a `u16 *row` walk from
           &mTileMap[0][col] (or mTileMap[0] + col) stepping 0x2e0 0x36c,
           with or without the dead `row = scene` kept; a `u16 (*row)[0x2e0]`
           row pointer with (*row)[col] 0x3bc. Without the SR-off bracket:
           mTileMap[i][col] is the right size but 76 of 230 words off, the
           u16 walk 0x36c, the row pointer 0x3b0. */
        do {
            idx = *(u16 *)(row + SNOW_OFF(mTileMap));
            tile = sSnowballCourseTiles[idx][0];
            scr = (u16 *)((char *)G2_GetBG2ScrPtr() + off);
            MI_CpuFill16(scr + j, v0 = tile, n);

            idx = *(u16 *)(row + SNOW_OFF(mTileMap));
            tile = sSnowballCourseTiles[idx][1];
            scr = (u16 *)((char *)G2_GetBG2ScrPtr() + off);
            MI_CpuFill16(scr + j + 1, v1 = tile, n);

            idx = *(u16 *)(row + SNOW_OFF(mTileMap));
            tile = sSnowballCourseTiles[idx][2];
            scr = (u16 *)((char *)G2_GetBG2ScrPtr() + off);
            MI_CpuFill16(scr + j + SNOWBALL_BG_ROW_ENTRIES, v2 = tile, n);

            idx = *(u16 *)(row + SNOW_OFF(mTileMap));
            tile = sSnowballCourseTiles[idx][3];
            scr = (u16 *)((char *)G2_GetBG2ScrPtr() + off);
            MI_CpuFill16(scr + j + (SNOWBALL_BG_ROW_ENTRIES + 1), v3 = tile, n);

            idx = *(u16 *)(row + SNOW_OFF(mTileMap));
            tile = sSnowballCourseTiles[idx][0];
            scr = (u16 *)((char *)G2S_GetBG2ScrPtr() + off);
            MI_CpuFill16(scr + j, v4 = tile, n);

            idx = *(u16 *)(row + SNOW_OFF(mTileMap));
            tile = sSnowballCourseTiles[idx][1];
            scr = (u16 *)((char *)G2S_GetBG2ScrPtr() + off);
            MI_CpuFill16(scr + j + 1, v5 = tile, n);

            idx = *(u16 *)(row + SNOW_OFF(mTileMap));
            tile = sSnowballCourseTiles[idx][2];
            scr = (u16 *)((char *)G2S_GetBG2ScrPtr() + off);
            MI_CpuFill16(scr + j + SNOWBALL_BG_ROW_ENTRIES, v6 = tile, n);

            idx = *(u16 *)(row + SNOW_OFF(mTileMap));
            tile = sSnowballCourseTiles[idx][3];
            scr = (u16 *)((char *)G2S_GetBG2ScrPtr() + off);
            MI_CpuFill16(scr + j + (SNOWBALL_BG_ROW_ENTRIES + 1), v7 = tile, n);

            row += SNOWBALL_LANE_STRIDE;
            j += SNOWBALL_BG_TILE_ENTRIES;
            i += 1;
        } while (i < SNOWBALL_NUM_LANES);
        return;
    }

    masked = col & SNOWBALL_TILE_MASK;
    i = 0;
    j = i;
    row = scene + (col << 1);
    off = masked << 7;
    n = SNOWBALL_BG_ENTRY_BYTES;
    k842 = SNOWBALL_BG_B2_BELOW_RIGHT;
    do {
        idx = *(u16 *)(row + SNOW_OFF(mTileMap));
        tile = sSnowballCourseTiles[idx][0];
        scr = (u16 *)((char *)G2_GetBG2ScrPtr() + SNOWBALL_BG_BLOCK2 + off);
        MI_CpuFill16(scr + j, w0 = tile, n);

        idx = *(u16 *)(row + SNOW_OFF(mTileMap));
        tile = sSnowballCourseTiles[idx][1];
        scr = (u16 *)((char *)G2_GetBG2ScrPtr() + SNOWBALL_BG_B2_RIGHT + off);
        MI_CpuFill16(scr + j, w1 = tile, n);

        idx = *(u16 *)(row + SNOW_OFF(mTileMap));
        tile = sSnowballCourseTiles[idx][2];
        scr = (u16 *)((char *)G2_GetBG2ScrPtr() + SNOWBALL_BG_B2_BELOW + off);
        MI_CpuFill16(scr + j, w2 = tile, n);

        idx = *(u16 *)(row + SNOW_OFF(mTileMap));
        tile = sSnowballCourseTiles[idx][3];
        scr = (u16 *)((char *)G2_GetBG2ScrPtr() + k842 + off);
        MI_CpuFill16(scr + j, w3 = tile, n);

        idx = *(u16 *)(row + SNOW_OFF(mTileMap));
        tile = sSnowballCourseTiles[idx][0];
        scr = (u16 *)((char *)G2S_GetBG2ScrPtr() + SNOWBALL_BG_BLOCK2 + off);
        MI_CpuFill16(scr + j, w4 = tile, n);

        idx = *(u16 *)(row + SNOW_OFF(mTileMap));
        tile = sSnowballCourseTiles[idx][1];
        scr = (u16 *)((char *)G2S_GetBG2ScrPtr() + SNOWBALL_BG_B2_RIGHT + off);
        MI_CpuFill16(scr + j, w5 = tile, n);

        idx = *(u16 *)(row + SNOW_OFF(mTileMap));
        tile = sSnowballCourseTiles[idx][2];
        scr = (u16 *)((char *)G2S_GetBG2ScrPtr() + SNOWBALL_BG_B2_BELOW + off);
        MI_CpuFill16(scr + j, w6 = tile, n);

        idx = *(u16 *)(row + SNOW_OFF(mTileMap));
        tile = sSnowballCourseTiles[idx][3];
        scr = (u16 *)((char *)G2S_GetBG2ScrPtr() + k842 + off);
        MI_CpuFill16(scr + j, w7 = tile, n);

        row += SNOWBALL_LANE_STRIDE;
        j += SNOWBALL_BG_TILE_ENTRIES;
        i += 1;
    } while (i < SNOWBALL_NUM_LANES);
}
#pragma opt_strength_reduction on

/* The course generator.
 * Paints mTileMap row by row from the bottom of the course upwards, carving a
 * corridor between a left and a right edge cursor that random-walk one lane at
 * a time. Each row draws two kinds (0 hold, 1 pull in, 2 push out), clamps
 * them against the corridor width and against the dead zones at both ends of
 * the course, then paints solid 1 outside the corridor, a two-tile cap at each
 * wall and 0 in between. Obstacle tile 12 drops in on a cooldown and takes an
 * mArray1 slot with it. A second pass recolours the two goal rows, and a third
 * walks every solid tile to seed decoration tiles 0x1d..0x20 and the mArray2
 * props.
 *
 * FIVE SPELLINGS ARE LOAD-BEARING, all measured against the ROM on 2004/b56;
 * every one of them was worth whole blocks of registers, never one or two
 * instructions:
 *   - mArray1 and mArray2 carry their 8-byte stride in the TYPE (the header
 *     now spells them `s32 [0x80][2]`). Written as byte arrays with the
 *     stride in the expression, mwccarm strength-reduces `slot * 8` into a
 *     second induction variable, which costs the third pass the register the
 *     ROM keeps 0x7fff in and spills the constant 1 to the frame: +9 words.
 *   - `row` is declared AFTER rightKind. Declaration order picks the
 *     callee-saved register here: declared earlier it takes sb and rotates
 *     leftKind/rightKind/left/right one register each, 145 wrong words.
 *   - the goal-row pass, the prop pass and the first `left` fill each own
 *     their loop counter (goalRow/j, propRow/col, k). Sharing one `i` with
 *     the rest of the function swaps the counter and the derived row pointer
 *     between r1 and r2 in each of them.
 *   - the wide-corridor obstacle owns `wideLane` rather than sharing `lane`
 *     with the other two obstacle sites, which is what puts the lane in r2
 *     and the mArray1 scan counter in r1 the way the ROM has them.
 *   - `right - left` in the else arm stays an EXPRESSION. As a named local it
 *     is allocated a frame slot ahead of the three induction temporaries and
 *     every later slot shifts; the ROM spills it last, at sp+0x28.
 * The run of literal stores at sp+0x2c..0xc4 is not a table: it is mwccarm
 * hoisting one value per textual constant out of the row loop and spilling
 * all of them, which falls out of writing the constants inline. */
void dScMgSnowball_c::BuildCourse() {
    int k;
    int i;
    int left;
    int right;
    int leftKind;
    int rightKind;
    int row;
    int margin;
    int narrow;
    int wide;
    int prevLeft;
    int prevRight;
    int cooldown;
    int propRow;
    int lane;
    int slot;
    int roll;
    u16 tile;
    int goalRow;
    int col;
    int j;
    int wideLane;

    for (i = 0; i < SNOWBALL_NUM_BREAKABLES; i++) {
        mArray1Active[i] = 0;
        mArray1Kind[i] = 0;
        mArray1Hit[i] = 0;
    }
    for (i = 0; i < SNOWBALL_NUM_PROPS; i++) {
        mArray2Active[i] = 0;
    }
    mGoalCenterX = 0;

    if (IsAltVariant()) {
        narrow = SNOWBALL_MIN_WIDTH_ALT;
        wide = SNOWBALL_MAX_WIDTH_ALT;
        margin = SNOWBALL_EDGE_MARGIN_ALT;
    } else {
        narrow = SNOWBALL_MIN_WIDTH;
        wide = SNOWBALL_MAX_WIDTH;
        margin = SNOWBALL_EDGE_MARGIN;
    }

    rightKind = leftKind = 0;
    left = SNOWBALL_START_LEFT;
    right = SNOWBALL_START_RIGHT;
    cooldown = SNOWBALL_FIRST_COOLDOWN;

    for (row = mScrollLimit - 1; row >= 0; row--) {
        prevLeft = leftKind;
        prevRight = rightKind;
        leftKind = MgRandom(SNOWBALL_NUM_EDGE_KINDS);
        rightKind = MgRandom(SNOWBALL_NUM_EDGE_KINDS);

        if (row >= mScrollLimit - SNOWBALL_PLAIN_ROWS) {
            rightKind = leftKind = 0;
        } else if (row <= mGoalY / SNOWBALL_TILE_SIZE) {
            rightKind = leftKind = 0;
        } else if (right - left <= narrow) {
            if (leftKind == SNOWBALL_EDGE_IN) {
                leftKind = 0;
            }
            if (rightKind == SNOWBALL_EDGE_IN) {
                rightKind = 0;
            }
        } else if (right - left == narrow + 1 && leftKind == SNOWBALL_EDGE_IN && rightKind == SNOWBALL_EDGE_IN) {
            rightKind = leftKind = 0;
        } else if (right - left >= wide) {
            if (leftKind == SNOWBALL_EDGE_OUT) {
                leftKind = 0;
            }
            if (rightKind == SNOWBALL_EDGE_OUT) {
                rightKind = 0;
            }
        } else if (right - left == wide - 1 && leftKind == SNOWBALL_EDGE_OUT && rightKind == SNOWBALL_EDGE_OUT) {
            rightKind = leftKind = 0;
        }

        switch (leftKind) {
        case 0:
            break;
        case SNOWBALL_EDGE_IN:
            if (prevLeft == SNOWBALL_EDGE_OUT) {
                leftKind = 0;
            } else if (left >= margin) {
                if (prevLeft == 0) {
                    leftKind = SNOWBALL_EDGE_OUT;
                    left--;
                } else {
                    leftKind = 0;
                }
            }
            break;
        case SNOWBALL_EDGE_OUT:
            if (prevLeft == SNOWBALL_EDGE_IN) {
                leftKind = 0;
            } else if (left < 1) {
                if (prevLeft == 0) {
                    leftKind = SNOWBALL_EDGE_IN;
                } else {
                    leftKind = 0;
                }
            } else {
                left--;
            }
            break;
        default:
            leftKind = 0;
            break;
        }

        switch (rightKind) {
        case 0:
            break;
        case SNOWBALL_EDGE_IN:
            if (prevRight == SNOWBALL_EDGE_OUT) {
                rightKind = 0;
            } else if (right <= SNOWBALL_NUM_LANES - margin) {
                if (prevRight == 0) {
                    rightKind = SNOWBALL_EDGE_OUT;
                    right++;
                } else {
                    rightKind = 0;
                }
            }
            break;
        case SNOWBALL_EDGE_OUT:
            if (prevRight == SNOWBALL_EDGE_IN) {
                rightKind = 0;
            } else if (right >= SNOWBALL_NUM_LANES - 1) {
                if (prevRight == 0) {
                    rightKind = SNOWBALL_EDGE_IN;
                } else {
                    rightKind = 0;
                }
            } else {
                right++;
            }
            break;
        default:
            rightKind = 0;
            break;
        }

        for (k = 0; k < left; k++) {
            mTileMap[k][row] = SNOWBALL_TILE_WALL;
        }
        switch (leftKind) {
        case 0:
            mTileMap[left][row] = SNOWBALL_TILE_WALL_LEFT;
            mTileMap[left + 1][row] = 0;
            break;
        case SNOWBALL_EDGE_IN:
            mTileMap[left][row] = SNOWBALL_TILE_WALL_NOT_BR;
            mTileMap[left + 1][row] = SNOWBALL_TILE_WALL_TL;
            break;
        case SNOWBALL_EDGE_OUT:
            mTileMap[left][row] = SNOWBALL_TILE_WALL_NOT_TR;
            mTileMap[left + 1][row] = SNOWBALL_TILE_WALL_BL;
            break;
        }
        for (i = left + SNOWBALL_CAP_WIDTH; i < right - 1; i++) {
            mTileMap[i][row] = 0;
        }
        switch (rightKind) {
        case 0:
            mTileMap[right - 1][row] = 0;
            mTileMap[right][row] = SNOWBALL_TILE_WALL_RIGHT;
            break;
        case SNOWBALL_EDGE_IN:
            mTileMap[right - 1][row] = SNOWBALL_TILE_WALL_TR;
            mTileMap[right][row] = SNOWBALL_TILE_WALL_NOT_BL;
            break;
        case SNOWBALL_EDGE_OUT:
            mTileMap[right - 1][row] = SNOWBALL_TILE_WALL_BR;
            mTileMap[right][row] = SNOWBALL_TILE_WALL_NOT_TL;
            break;
        }
        for (i = right + 1; i < SNOWBALL_NUM_LANES; i++) {
            mTileMap[i][row] = SNOWBALL_TILE_WALL;
        }

        if (leftKind == SNOWBALL_EDGE_IN) {
            left++;
        }
        if (rightKind == SNOWBALL_EDGE_IN) {
            right--;
        }
        if (row == mGoalY / SNOWBALL_TILE_SIZE - 1) {
            mGoalCenterX = (right + left + 1) * SNOWBALL_TILE_SIZE / 2 << 12;
        }

        if (row > mGoalY / SNOWBALL_TILE_SIZE + SNOWBALL_GOAL_CLEAR) {
            if (cooldown > 0) {
                cooldown--;
            } else if (IsAltVariant() && row < mScrollLimit / 2) {
                if (right - left >= SNOWBALL_WIDE_CORRIDOR) {
                    if (MgRandom(SNOWBALL_ODDS_ALT) == 0) {
                        if (MgRandom(SNOWBALL_NUM_SIDES) == 0) {
                            lane = left + SNOWBALL_OBSTACLE_INSET;
                        } else {
                            lane = right - SNOWBALL_OBSTACLE_INSET;
                        }
                        mTileMap[lane][row] = SNOWBALL_TILE_BREAKABLE;
                        cooldown = SNOWBALL_OBSTACLE_GAP;
                        for (i = 0; i < SNOWBALL_NUM_BREAKABLES; i++) {
                            if (mArray1Active[i] == 0) {
                                mArray1[i].x = (lane * SNOWBALL_TILE_SIZE + SNOWBALL_TILE_HALF) << 12;
                                mArray1[i].y = (row * SNOWBALL_TILE_SIZE + SNOWBALL_TILE_HALF) << 12;
                                mArray1Active[i] = 1;
                                break;
                            }
                        }
                    }
                }
            } else {
                if (right - left >= SNOWBALL_WIDE_CORRIDOR) {
                    if (MgRandom(SNOWBALL_ODDS) == 0) {
                        wideLane = left + MgRandom(right - left - (SNOWBALL_OBSTACLE_INSET + 1)) + SNOWBALL_OBSTACLE_INSET;
                        mTileMap[wideLane][row] = SNOWBALL_TILE_BREAKABLE;
                        cooldown = SNOWBALL_OBSTACLE_GAP;
                        for (i = 0; i < SNOWBALL_NUM_BREAKABLES; i++) {
                            if (mArray1Active[i] == 0) {
                                mArray1[i].x = (wideLane * SNOWBALL_TILE_SIZE + SNOWBALL_TILE_HALF) << 12;
                                mArray1[i].y = (row * SNOWBALL_TILE_SIZE + SNOWBALL_TILE_HALF) << 12;
                                mArray1Active[i] = 1;
                                break;
                            }
                        }
                    }
                } else if (right - left >= SNOWBALL_MEDIUM_CORRIDOR) {
                    if (MgRandom(SNOWBALL_ODDS) == 0) {
                        if (MgRandom(SNOWBALL_NUM_SIDES) == 0) {
                            lane = left + SNOWBALL_OBSTACLE_INSET;
                        } else {
                            lane = right - SNOWBALL_OBSTACLE_INSET;
                        }
                        mTileMap[lane][row] = SNOWBALL_TILE_BREAKABLE;
                        cooldown = SNOWBALL_OBSTACLE_GAP;
                        for (i = 0; i < SNOWBALL_NUM_BREAKABLES; i++) {
                            if (mArray1Active[i] == 0) {
                                mArray1[i].x = (lane * SNOWBALL_TILE_SIZE + SNOWBALL_TILE_HALF) << 12;
                                mArray1[i].y = (row * SNOWBALL_TILE_SIZE + SNOWBALL_TILE_HALF) << 12;
                                mArray1Active[i] = 1;
                                break;
                            }
                        }
                    }
                }
            }
        }
    }

    if (IsAltVariant()) {
        for (i = 0; i < SNOWBALL_NUM_BREAKABLES; i++) {
            if (mArray1Active[i] == 1) {
                if (MgRandom(SNOWBALL_NUM_SIDES) == 0) {
                    mArray1Kind[i] = 1;
                }
            }
        }
    }

    for (goalRow = mGoalY / SNOWBALL_TILE_SIZE - 1; goalRow <= mGoalY / SNOWBALL_TILE_SIZE; goalRow++) {
        for (j = 0; j < SNOWBALL_NUM_LANES; j++) {
            tile = mTileMap[j][goalRow];
            if (tile == 0) {
                mTileMap[j][goalRow] = SNOWBALL_TILE_GOAL_EMPTY;
            } else if (tile == SNOWBALL_TILE_WALL_LEFT) {
                mTileMap[j][goalRow] = SNOWBALL_TILE_GOAL_WALL_LEFT;
            } else if (tile == SNOWBALL_TILE_WALL_RIGHT) {
                mTileMap[j][goalRow] = SNOWBALL_TILE_GOAL_WALL_RIGHT;
            }
        }
    }

    slot = 0;
    for (propRow = mScrollLimit - 1; propRow >= 0; propRow--) {
        for (col = 0; col < SNOWBALL_NUM_LANES; col++) {
            if (mTileMap[col][propRow] == 1) {
                roll = MgRandom(SNOWBALL_PROP_ODDS);
                if (roll < SNOWBALL_NUM_DECOR) {
                    mTileMap[col][propRow] = (roll + SNOWBALL_TILE_DECOR_FIRST);
                } else if (roll == SNOWBALL_PROP_PLACE) {
                    if (slot < SNOWBALL_NUM_PROPS) {
                        mArray2[slot].x = (col * SNOWBALL_TILE_SIZE + SNOWBALL_TILE_HALF) << 12;
                        mArray2[slot].y = (propRow * SNOWBALL_TILE_SIZE + SNOWBALL_TILE_HALF) << 12;
                        mArray2Active[slot] = 1;
                        mArray2Kind[slot] = MgRandom(SNOWBALL_NUM_PROP_KINDS);
                        slot++;
                    }
                }
            }
        }
    }
}

void dScMgSnowball_c::ResetScene() {
    Vector3 axis;
    int i;
    int y;
    Vector2 *saved;

    if (IsAltVariant()) {
        mStartY = SNOWBALL_ROWS_ALT * SNOWBALL_TILE_SIZE - SNOWBALL_START_MARGIN;
        mGoalY = SNOWBALL_GOAL_Y;
        mScrollLimit = SNOWBALL_ROWS_ALT;
        mTimeLeft = SNOWBALL_TIME_ALT;
    } else {
        mStartY = SNOWBALL_ROWS_NORMAL * SNOWBALL_TILE_SIZE - SNOWBALL_START_MARGIN;
        mGoalY = SNOWBALL_GOAL_Y;
        mScrollLimit = SNOWBALL_ROWS_NORMAL;
        mTimeLeft = SNOWBALL_TIME_NORMAL;
    }

    GX_SetDispSelect(GX_DISP_SELECT_SUB_MAIN);
    mScreensSwapped = 1;
    Mg_SetTopScreenYOffset(SNOWBALL_TOP_YOFFSET);

    y = mStartY;
    mPos.x = FX32_CONST(128);
    mPos.y = y << 12;
    mSoundPos = mPos;
    y = mPos.y;
    mScroll.x = 0;
    mScroll.y = y - FX32_CONST(400);

    y = mScroll.y >> 12;
    SetBg2Offset(SNOWBALL_BG2_X_SECOND, y);
    SetBg3Offset(0, mScroll.y >> 12);
    SetSubBg2Offset(0, (mScroll.y >> 12) + SNOWBALL_SCREEN_DY);
    SetSubBg3Offset(0, (mScroll.y >> 12) + SNOWBALL_SCREEN_DY);

    G2_SetBG2Offset(SNOWBALL_BG2_X_SECOND, mScroll.y >> 12);
    G2_SetBG3Offset(0, mScroll.y >> 12);
    G2S_SetBG2Offset(0, (mScroll.y >> 12) + SNOWBALL_SCREEN_DY);
    G2S_SetBG3Offset(0, (mScroll.y >> 12) + SNOWBALL_SCREEN_DY);

    mPrevPos = mPos;
    /* kept: copied through a pointer; `mDrawPos = mPrevPos;` directly
       reschedules ResetScene (measured on 2004/b56). */
    saved = &mPrevPos;
    mDrawPos = *saved;
    mVel.x = 0;
    mVel.y = 0;
    mBallSize = SNOWBALL_SIZE_MIN;
    mRollAngle = 0;
    mAngleY = 0;
    mHeadingAngle = 0;
    mPrevRollAngle = 0;
    mPrevAngleY = 0;
    mPrevHeadingAngle = 0;

    /* Constructed on the first call: mwcc emits the guard test, the three
       stores and the ~Vector3() registration inline here. */
    static Vector3 sUnitY(0, FX32_ONE, 0);

    mSpinAxis = sUnitY;
    Vec3_NormalizeTo(&axis, &mSpinAxis);

    mSpinQuat[0] = gIdentityQuaternion.x;
    mSpinQuat[1] = gIdentityQuaternion.y;
    mSpinQuat[2] = gIdentityQuaternion.z;
    mSpinQuat[3] = gIdentityQuaternion.w;
    Quaternion_FromVector3(mSpinQuat, &sUnitY, &mSpinAxis);
    Quaternion_Normalize(mSpinQuat);

    UpdateCamera();
    for (i = 0; i < SNOWBALL_NUM_PROBES; i++) {
        mProbeHit[i] = 0;
        mProbePush[i] = 0;
        mProbeWater[i] = 0;
    }

    mScore = 0;
    mHitBreakable = 0;
    mAllWater = 0;
    mState = SNOWBALL_COUNT_IN;
    mUphillDebt = 0;
    mMeltStarted = 0;

    Bit_InitAll();
    SnowSpray_ClearAll();

    mCountdownTimer = SNOWBALL_COUNTIN_TOTAL;
    mCrashTimer = 0;
    mAnimCounter = 0;
    mSoundPending = 0;
    mEndDelayTimer = 0;
}

/* Slot 9. Draws the course meter, the snowball, and every live mArray1 and
 * mArray2 slot inside the visible scroll window. */
s32 dScMgSnowball_c::Render() {
    Vector3 light;
    Vector3 scale;

    mAnimCounter++;
    if (mAnimCounter >= SNOWBALL_ANIM_FRAMES) {
        mAnimCounter = 0;
    }

    {
        int base = mGoalY;
        int t = (((mPos.y >> 0xc) - base) * SNOWBALL_METER_SPAN) / (mStartY - base);
        Mg_RenderSpriteBoth(sSnowballCourseMeterSprites[0], SNOWBALL_METER_X, t + SNOWBALL_METER_TOP, -1, 0);
    }
    Mg_RenderSpriteBoth(sSnowballCourseMeterSprites[1], SNOWBALL_METER_X, SNOWBALL_METER_FRAME_Y, -1, 0);

    light.z = -FX32_CONST(0.998);
    light.y = 0;
    light.x = 0;
    Vec3_RotateX(&light, -DEG(45));
    G3_LightVector(GX_LIGHTID_0, light.x, light.y, light.z);
    G3_LightColor(GX_LIGHTID_0, GX_RGB(31, 31, 31));

    {
        int t = mBallSize / 2 + mBallSize * 4;
        scale.x = t;
        scale.y = t;
        scale.z = t;
        if (mBallSize > 0) {
            mModel.Render(&scale);
        }
    }

    RedrawCourse();

    for (int i = 0; i < SNOWBALL_NUM_BREAKABLES; i++) {
        if (mArray1Active[i] == 1) {
            if (mArray1[i].y >= mScroll.y - FX32_CONST(32) &&
                mArray1[i].y < mScroll.y + FX32_CONST(416) + (Mg_GetTopScreenYOffset() << 0xc)) {
                if (mArray1Kind[i] == 1) {
                    int idx = (mAnimCounter / 4) & (SNOWBALL_BREAK_FRAMES - 1);
                    if (mArray1Hit[i] == 1)
                        idx += SNOWBALL_BREAK_FRAMES;
                    Mg_RenderSpriteBoth(sSnowballBreakableAnimSprites[idx],
                                        (mArray1[i].x - mScroll.x) >> 0xc,
                                        ((mArray1[i].y - mScroll.y) >> 0xc) - SNOWBALL_SCREEN_DY, -1, -1);
                } else {
                    Mg_RenderSpriteBoth(sSnowballBreakableSprite, (mArray1[i].x - mScroll.x) >> 0xc,
                                        ((mArray1[i].y - mScroll.y) >> 0xc) - SNOWBALL_SCREEN_DY, -1, SNOWBALL_LAYER_MID);
                }
            }
        }
    }

    for (int i = 0; i < SNOWBALL_NUM_PROPS; i++) {
        if (mArray2Active[i] == 1) {
            if (mArray2[i].y >= mScroll.y - FX32_CONST(64) &&
                mArray2[i].y < mScroll.y + FX32_CONST(448) + (Mg_GetTopScreenYOffset() << 0xc)) {
                switch (mArray2Kind[i]) {
                case SNOWBALL_PROP_PLAIN_A:
                case SNOWBALL_PROP_PLAIN_B:
                case SNOWBALL_PROP_PLAIN_C:
                    Mg_RenderSpriteBoth(sSnowballObstacleSprite, (mArray2[i].x - mScroll.x) >> 0xc,
                                        ((mArray2[i].y - mScroll.y) >> 0xc) - SNOWBALL_SCREEN_DY, -1, SNOWBALL_LAYER_FRONT);
                    break;
                case SNOWBALL_PROP_SIDE: {
                    int x = mArray2[i].x;
                    Mg_RenderSpriteBoth(sSnowballObstacleSideSprites[x < FX32_CONST(128)],
                                        (x - mScroll.x) >> 0xc,
                                        ((mArray2[i].y - mScroll.y) >> 0xc) - SNOWBALL_SCREEN_DY, -1, SNOWBALL_LAYER_FRONT);
                    break;
                }
                }
            }
        }
    }

    Mg_RenderSpriteBoth(sSnowballBallSprite, (mDrawPos.x - mScroll.x) >> 0xc,
                        ((mDrawPos.y - mScroll.y) >> 0xc) - SNOWBALL_SCREEN_DY, -1, SNOWBALL_LAYER_MID);

    {
        if (mCountdownTimer <= SNOWBALL_SEC(SNOWBALL_COUNTIN_SECS) && mCountdownTimer > SNOWBALL_SEC(1)) {
            int q = mCountdownTimer / SNOWBALL_SEC(1);
            if (q >= SNOWBALL_COUNT_MAX_NUM + 1)
                q = SNOWBALL_COUNT_MAX_NUM;
            Mg_DrawNumberRotated(SNOWBALL_CENTER_X, SNOWBALL_CENTER_Y, q, -1, -1, SNOWBALL_NUMBER_ARG, 0);
        } else {
            int mode = mState;
            if (mode == SNOWBALL_ROLLING || mode == SNOWBALL_GOAL ||
                (mode == SNOWBALL_GOAL_END && mEndDelayTimer > 0) ||
                (mode == SNOWBALL_MELT && mCrashTimer <= SNOWBALL_SEC(1))) {
                int v = mTimeLeft;
                int q60 = v / SNOWBALL_SEC(1);
                int centis = v % SNOWBALL_SEC(1) * SNOWBALL_CENTISECS / SNOWBALL_SEC(1);
                int timerY;
                int ones;
                if (v < SNOWBALL_TIMER_SHOWN) {
                    timerY = SNOWBALL_TIMER_Y;
                } else if (v >= SNOWBALL_TIMER_SHOWN + SNOWBALL_TIMER_SLIDE_FRAMES) {
                    timerY = -(SNOWBALL_TIMER_SLIDE - SNOWBALL_TIMER_Y);
                } else {
                    timerY = ((SNOWBALL_TIMER_SHOWN - v) * SNOWBALL_TIMER_SLIDE) / SNOWBALL_TIMER_SLIDE_FRAMES + SNOWBALL_TIMER_Y;
                }
                Mg_DrawBigNumber(SNOWBALL_TIMER_X_SECS, timerY, q60, -1, -1, 1, 0);
                Mg_DrawBigNumber(SNOWBALL_TIMER_X_TENTHS, timerY, centis / SNOWBALL_DIGIT_BASE, -1, -1, 1, 0);
                ones = centis % SNOWBALL_DIGIT_BASE;
                if (ones == SNOWBALL_DIGIT_BASE / 2 || ones == 0) {
                    Mg_DrawBigNumber(SNOWBALL_TIMER_X_HUNDREDTHS, timerY, ones, -1, -1, 1, 0);
                } else {
                    Mg_DrawBigNumber(SNOWBALL_TIMER_X_HUNDREDTHS, timerY, ones + 1, -1, -1, 1, 0);
                }
                Mg_RenderSpriteBothMtx(sSnowballTextSpritesByLanguage[GetGameLanguage()][SNOWBALL_TIMER_TEXT_A], SNOWBALL_TIMER_TEXT_A_X,
                                       timerY, 0);
                Mg_RenderSpriteBothMtx(sSnowballTextSpritesByLanguage[GetGameLanguage()][SNOWBALL_TIMER_TEXT_B], SNOWBALL_TIMER_TEXT_B_X,
                                       timerY, 0);
            }
        }
    }

    Bit_DrawAll();
    SnowSpray_DrawAll();
    return 1;
}

/* Slot 6. The five-state snowball roll: 0 counts in, 1 steers with the
 * touch screen and grows the ball, 2 and 3 are the crash, 4 is the melt and
 * 5 is over.
 */
s32 dScMgSnowball_c::Behavior() {
    int scrollStart, scrollMax;
    int speed;
    int slot, held, touched;
    s16 heading;
    Vector2 steer;
    Vector2 moved;
    Vector3 part;
    int v, q, t;
    unsigned short m;
    int gate;
    int id2, id1;
    Particle::System *p;

    if (mPromptBlinkCount == 0) {
        mPromptEnabled = 1;
        mPromptBlinkCount = 1;
        mPromptBlinkTimer = 0;
    }

    mPrevRollAngle = mRollAngle;
    mPrevAngleY = mAngleY;
    mPrevHeadingAngle = mHeadingAngle;
    mPrevPos = mPos;

    scrollMax = (mScrollLimit << 16) - FX32_CONST(464);
    scrollStart = mScroll.y;

    switch (mState) {
    case SNOWBALL_COUNT_IN:
        mCountdownTimer -= 1;
        v = mCountdownTimer;
        if (v == SNOWBALL_SEC(1)) {
            mState = SNOWBALL_ROLLING;
            Mg_ShowBanner(MG_BANNER_START, SNOWBALL_CENTER_X, SNOWBALL_CENTER_Y, 0, -1, MG_BANNER_STYLE_AUTO);
            Sound_PlayBank2_2D(NCS_SE_SYS_START_COUNT_0);
        } else if (v == SNOWBALL_BEEP_C || v == SNOWBALL_BEEP_B || v == SNOWBALL_BEEP_A) {
            Sound_PlayBank2_2D(NCS_SE_SYS_START_COUNT_1);
        }
        break;

    case SNOWBALL_ROLLING:
        if (mCountdownTimer > 0) {
            mCountdownTimer -= 1;
            if (mCountdownTimer == 0)
                FreeGfxSlotsById(MG_BANNER_START);
        }

        slot = gActivePlayerSlot;
        held = gTouchInfo[slot].held;
        touched = 0;
        if (held != 0)
            touched = (gTouchInfo[slot].edge != 0);
        if (touched != 0) {
            int vb = gTouchInfo[slot].y;
            int va = gTouchInfo[slot].x;
            mTouch.x = va;
            mTouch.y = vb;
        } else if (held != 0) {
            int tx = gTouchInfo[slot].x;
            steer.x = ((tx - mTouch.x) << 12) / SNOWBALL_STEER_DIV;
            int ty = gTouchInfo[slot].y;
            steer.y = ((ty - mTouch.y) << 12) / SNOWBALL_STEER_DIV;
            mTouch.x = tx;
            mTouch.y = ty;
            if (steer.Len() >= FX32_CONST(0.25)) {
                steer.x = 0;
                steer.y = 0;
            }
            heading = cstd::atan2(mVel.y, mVel.x);
            steer.Rotate(-heading);
            steer.y = steer.y << 2;
            steer.Rotate(heading);
            if (mVel.y >= 0) {
                if (steer.y > 0)
                    steer.y = 0;
            }
            if (steer.y > 0) {
                if (steer.y >= -mVel.y) {
                    mVel.y = 0;
                    steer.y = 0;
                }
            }
            mVel.x += steer.x;
            mVel.y += steer.y;
        }

        if (mVel.x != 0 || mVel.y != 0) {
            if (mVel.Len() >= FX32_CONST(8) && mVel.Normalize() != 0)
                mVel.Scale(FX32_CONST(8));
        }
        UpdateSnowball();

        mPos.x += mVel.x;
        mPos.y += mVel.y;

        if (mPos.y >= mPrevPos.y) {
            mUphillDebt += mPos.y - mPrevPos.y;
        } else if (mUphillDebt > 0) {
            mUphillDebt += mPos.y - mPrevPos.y;
            if (mUphillDebt < 0) {
                mBallSize += (-mUphillDebt) / SNOWBALL_GROW_DIV;
                mUphillDebt = 0;
            }
        } else {
            mBallSize += (mPrevPos.y - mPos.y) / SNOWBALL_GROW_DIV;
        }

        if (mBallSize >= SNOWBALL_SIZE_MAX)
            mBallSize = SNOWBALL_SIZE_MAX;
        moved.SetDiff(&mPos, &mSoundPos);
        gate = moved.Len() >= FX32_CONST(48);
        if (gate != 0) {
            mSoundPos = mPos;
            if (mBallSize < SNOWBALL_SIZE_SMALL)
                PlayBank2AtScreenX(NCS_SE_MGM_SB_SMALL, mPos.x);
            else if (mBallSize < SNOWBALL_SIZE_MEDIUM)
                PlayBank2AtScreenX(NCS_SE_MGM_SB_MEDIUM, mPos.x);
            else
                PlayBank2AtScreenX(NCS_SE_MGM_SB_LARGE, mPos.x);
        }

        mScroll.y = mPos.y - FX32_CONST(400);
        if (mScroll.y > scrollStart)
            mScroll.y = scrollStart;
        if (mScroll.y < 0)
            mScroll.y = 0;
        if (mScroll.y >= scrollMax)
            mScroll.y = scrollMax;

        if (mVel.Len() >= SNOWBALL_ROLL_MIN_SPEED) {
            v = mVel.Len();
            q = v * SNOWBALL_ROLL_RATE / mBallSize;
            mRollAngle += (u16)q;
            m = cstd::atan2(mVel.x, mVel.y);
            ApproachLinear(mHeadingAngle, m, (mVel.Len() / 16));
        }

        if (mAllWater == 1 || mTimeLeft <= 0) {
            mMeltStarted = 1;
            mState = SNOWBALL_MELT;
            break;
        }
        mTimeLeft -= 1;
        mScore += 1;
        t = mTimeLeft;
        if (t % SNOWBALL_SEC(1) == 0) {
            Sound_PlayBank2_2D(NCS_SE_SYS_START_COUNT_1);
        } else {
            if (t < SNOWBALL_TIMER_SHOWN && t % (SNOWBALL_SEC(1) / 2) == 0)
                Sound_PlayBank2_2D(NCS_SE_SYS_START_COUNT_1);
            else if (t < SNOWBALL_QUICK_TICK_TIME && t % (SNOWBALL_SEC(1) / 4) == 0)
                Sound_PlayBank2_2D(NCS_SE_SYS_START_COUNT_1);
        }
        if (mPos.y - mBallSize < (mGoalY << 12) + SNOWBALL_GOAL_MARGIN) {
            Mg_SubmitScore(mScore);
            mState = SNOWBALL_GOAL;
            Sound::PlayBank2_2D(NCS_SE_MGH_SB_GOAL);
        }
        break;

    case SNOWBALL_GOAL:
        mCrashTimer += 1;
        if (mCrashTimer >= SNOWBALL_SEC(1)) {
            Mg_SetNextBanner(MG_BANNER_GOAL);
            Mg_SetSharedState(MG_STATE_FINISHED);
            mEndDelayTimer = SNOWBALL_END_DELAY;
            mState = SNOWBALL_GOAL_END;
        }
        /* fall through */

    case SNOWBALL_GOAL_END:
        mPromptEnabled = 0;
        if (mEndDelayTimer > 0)
            mEndDelayTimer -= 1;
        slot = gActivePlayerSlot;
        held = gTouchInfo[slot].held;
        touched = 0;
        if (held != 0)
            touched = (gTouchInfo[slot].edge != 0);
        if (touched != 0)
            mEndDelayTimer = 0;
        UpdateSnowball();

        if (mVel.x != 0 || mVel.y != 0) {
            speed = mVel.Len();
            if (mPos.y < FX32_CONST(192))
                speed -= SNOWBALL_BRAKE;
            if (speed < 0) {
                mVel.x = 0;
                mVel.y = 0;
            } else if (mVel.Normalize() != 0) {
                mVel.Scale(speed);
            }
        }

        mPos.x += mVel.x;
        mPos.y += mVel.y;
        if (mPos.y < FX32_CONST(232))
            mScreensSwapped = 0;
        else
            mScreensSwapped = 1;

        if (mVel.Len() >= SNOWBALL_ROLL_MIN_SPEED) {
            v = mVel.Len();
            q = v * SNOWBALL_ROLL_RATE / mBallSize;
            mRollAngle += (u16)q;
            mHeadingAngle = cstd::atan2(mVel.x, mVel.y);
        }

        mScroll.y = mPos.y - FX32_CONST(400);
        if (mScroll.y > scrollStart)
            mScroll.y = scrollStart;
        if (mScroll.y < 0)
            mScroll.y = 0;
        if (mScroll.y >= scrollMax)
            mScroll.y = scrollMax;
        break;

    case SNOWBALL_MELT:
        if (mCrashTimer < SNOWBALL_SEC(1)) {
            if (mVel.x != 0 || mVel.y != 0) {
                speed = mVel.Len() + FX32_CONST(0.0625);
                if (speed >= FX32_CONST(8))
                    speed = FX32_CONST(8);
                if (mVel.Normalize() != 0)
                    mVel.Scale(speed);
            }
            mCrashTimer += 1;
        } else if (mCrashTimer == SNOWBALL_SEC(1)) {
            if (mBallSize > 0) {
                mBallSize -= SNOWBALL_MELT_STEP;
                if (mBallSize <= 0) {
                    int t1, t0;
                    mBallSize = 0;
                    t1 = mScroll.y - mPos.y + FX32_CONST(272);
                    t0 = mPos.x - FX32_CONST(128);
                    part.x = t0;
                    part.y = t1;
                    part.z = FX32_CONST(32);
                    id1 =
                        Particle::System::New(0, kPtclMgSnowballHitA, part.x << 3, part.y << 3, part.z << 3, 0, 0);
                    id2 =
                        Particle::System::New(0, kPtclMgSnowballHitB, part.x << 3, part.y << 3, part.z << 3, 0, 0);
                    p = Particle::System::FromUniqueID(id1);
                    if (p != 0) {
                        /* 0x44 lies in Particle::System's unnamed pad_042. */
                        ((int *)p)[SNOWBALL_PTCL_WORD44_OFF / 4] = SNOWBALL_MELT_WORD44;
                        p->callbackParam = SNOWBALL_MELT_A_PARAM;
                        p->callbackVelocity = SNOWBALL_MELT_A_VEL;
                        p->callbackScale = SNOWBALL_MELT_A_SCALE;
                    }
                    p = Particle::System::FromUniqueID(id2);
                    if (p != 0) {
                        p->callbackParam = SNOWBALL_MELT_B_PARAM;
                        p->callbackScale = SNOWBALL_MELT_B_SCALE;
                    }
                    PlayBank2AtScreenX(NCS_SE_MGM_SB_OVER, mPos.x);
                    mCrashTimer += 1;
                }
            }
        } else {
            mCrashTimer += 1;
            if (mCrashTimer >= SNOWBALL_SEC(1) + SNOWBALL_SEC(1) / 2) {
                Mg_SetNextBanner(MG_BANNER_TIME_OVER);
                Mg_SetSharedState(MG_STATE_RETRY_PROMPT);
                mState = SNOWBALL_OVER;
            }
        }

        if (mVel.Len() >= SNOWBALL_ROLL_MIN_SPEED) {
            v = mVel.Len();
            q = v * SNOWBALL_ROLL_RATE / mBallSize;
            mRollAngle += (u16)q;
            mHeadingAngle = cstd::atan2(mVel.x, mVel.y);
        }
        break;

    case SNOWBALL_OVER:
        mPromptEnabled = 0;
        break;
    }

    Bit_UpdateAll();
    SnowSpray_UpdateAll();
    UpdateCamera();
    return 1;
}

/* dScMgSnowball_c::OnGraphCallback2, from its vtable slot. */
int dScMgSnowball_c::OnGraphCallback2() {
    if (mMenuOpen == 0) {
        if (mScreensSwapped == 0) {
            GX_SetDispSelect(GX_DISP_SELECT_MAIN_SUB);
            SetBg2Offset(0, mScroll.y >> 12);
            SetBg3Offset(0, mScroll.y >> 12);
            SetSubBg2Offset(SNOWBALL_BG2_X_SECOND, (mScroll.y >> 12) + SNOWBALL_SCREEN_DY);
            SetSubBg3Offset(0, (mScroll.y >> 12) + SNOWBALL_SCREEN_DY);
            G2_SetBG2Offset(0, mScroll.y >> 12);
            G2_SetBG3Offset(0, mScroll.y >> 12);
            G2S_SetBG2Offset(SNOWBALL_BG2_X_SECOND, (mScroll.y >> 12) + SNOWBALL_SCREEN_DY);
            G2S_SetBG3Offset(0, (mScroll.y >> 12) + SNOWBALL_SCREEN_DY);
        } else {
            GX_SetDispSelect(GX_DISP_SELECT_SUB_MAIN);
            SetBg2Offset(SNOWBALL_BG2_X_SECOND, (mScroll.y >> 12) + SNOWBALL_SCREEN_DY);
            SetBg3Offset(0, (mScroll.y >> 12) + SNOWBALL_SCREEN_DY);
            SetSubBg2Offset(0, mScroll.y >> 12);
            SetSubBg3Offset(0, mScroll.y >> 12);
            G2_SetBG2Offset(SNOWBALL_BG2_X_SECOND, (mScroll.y >> 12) + SNOWBALL_SCREEN_DY);
            G2_SetBG3Offset(0, (mScroll.y >> 12) + SNOWBALL_SCREEN_DY);
            G2S_SetBG2Offset(0, mScroll.y >> 12);
            G2S_SetBG3Offset(0, mScroll.y >> 12);
        }
    }
    return dScMgBase_c::OnGraphCallback2() != 0;
}

/* dScMgSnowball_c::OnGraphCallback3, from its vtable slot. */
int dScMgSnowball_c::OnGraphCallback3() {
    return dScMgBase_c::OnGraphCallback3() != 0;
}

/* dScMgSnowball_c::OnGraphCallback0, from its vtable slot. */
int dScMgSnowball_c::OnGraphCallback0() {
    return dScMgBase_c::OnGraphCallback0() != 0;
}

/* Slot 3. Frees the BMD that InitResources parked in mBallBmd. */
s32 dScMgSnowball_c::CleanupResources() {
    Ov004_Deallocate(mBallBmd);
    return 1;
}

/* Slot 18, an override of dScMgBase_c::StartRound(int). The signature must repeat the base
   declaration exactly, or mwcc appends a slot instead of overriding. */
void dScMgSnowball_c::StartRound(int i) {
    Mg_SubmitScore(0);
    ResetScene();
    if (i != MG_STATE_FINISHED)
        return;
    BuildCourse();
    RedrawCourse();
}

/* Slot 0. Sets up both screens' BG2 and BG3 layers, loads the palettes and
 * tiles, then loads the snowball BMD into mBallBmd and hands it to mModel.
 * Returning 0 when dExtModel_c::SetFile fails aborts the scene. */
s32 dScMgSnowball_c::InitResources() {
    void *buf;

    gFrameStep = 1;
    GX_SetDispSelect(GX_DISP_SELECT_SUB_MAIN);
    mScreensSwapped = 1;

    G2_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_512x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9000,
                         GX_BG_CHARBASE_0x14000);
    G2_BG2Mosaic(false);
    G2_SetBG2Offset(0, 0);
    G2_SetBG2Priority(SNOWBALL_BG2_PRIORITY);

    G2S_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_512x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9000,
                          GX_BG_CHARBASE_0x14000);
    G2S_BG2Mosaic(false);
    G2S_SetBG2Offset(0, 0);
    G2S_SetBG2Priority(SNOWBALL_BG2_PRIORITY);

    G2_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xb000,
                         GX_BG_CHARBASE_0x14000);
    G2_BG3Mosaic(false);
    G2_SetBG3Offset(0, 0);
    G2_SetBG3Priority(SNOWBALL_BG3_PRIORITY);

    G2S_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xb000,
                          GX_BG_CHARBASE_0x14000);
    G2S_BG3Mosaic(false);
    G2S_SetBG3Offset(0, 0);
    G2S_SetBG3Priority(SNOWBALL_BG3_PRIORITY);

    LoadCompressedFileAt(ASSET_D_2D_MG_BG_YUKIDAMA_NCG_BIN, (u8 *)G2_GetBG2CharPtr() + SNOWBALL_CHAR_OFFSET);
    LoadCompressedFileAt(ASSET_D_2D_MG_BG_YUKIDAMA_NCG_BIN, (u8 *)G2S_GetBG2CharPtr() + SNOWBALL_CHAR_OFFSET);
    LoadCompressedFileAt(ASSET_D_2D_MG_BG_YUKA_NSC_BIN, G2_GetBG3ScrPtr());
    LoadCompressedFileAt(ASSET_D_2D_MG_BG_YUKA_NSC_BIN, G2S_GetBG3ScrPtr());

    gMainScreenLayers |= DISPLAY_LAYER_BG2 | DISPLAY_LAYER_BG3;
    gSubScreenLayers |= DISPLAY_LAYER_BG2 | DISPLAY_LAYER_BG3;

    buf = Ov004_LoadFileByPath(&sSnowballBgNclPath);
    DC_FlushRange(buf, SNOWBALL_PLTT_SIZE);
    GX_LoadBGPltt(buf, SNOWBALL_BG_PLTT_OFFSET, SNOWBALL_PLTT_SIZE);
    GXS_LoadBGPltt(buf, SNOWBALL_BG_PLTT_OFFSET, SNOWBALL_PLTT_SIZE);
    Ov004_Deallocate(buf);

    buf = Ov004_LoadFileByPath(&sSnowballNcgPath);
    DecompressLZ16(buf, G2_GetOBJCharPtr());
    DecompressLZ16(buf, G2S_GetOBJCharPtr());
    Ov004_Deallocate(buf);

    buf = Ov004_LoadFileByPath(&sSnowballNclPath);
    DC_FlushRange(buf, SNOWBALL_PLTT_SIZE);
    GX_LoadOBJPltt(buf, 0, SNOWBALL_PLTT_SIZE);
    GXS_LoadOBJPltt(buf, 0, SNOWBALL_PLTT_SIZE);
    Ov004_Deallocate(buf);

    G2_SetBG0Priority(1);
    G3X_SetFog(false, 0, SNOWBALL_FOG_SLOPE, SNOWBALL_FOG_OFFSET);
    G3X_AlphaBlend(true);
    InitialiseVramGlobals();

    mBallBmd = (BMD_File *)Ov004_LoadFileByPath(&sSnowballSnowmanHeadBmdPath);
    dExtSimpleModel_c::UpdateFileOffsets(*mBallBmd);

    if (!mModel.SetFile(mBallBmd, 1, -1))
        return 0;

    G2_SetBG0Priority(1);
    gMainScreenLayers |= DISPLAY_LAYER_BG0;

    ResetScene();
    BuildCourse();
    RedrawCourse();
    return 1;
}

/* Everything but the `= 0` at 0xabf4 is compiler-generated: the base C2, the
   two vptr stores (dScMgSingle3DBase_c's, then this class's own, which lands
   on the cartridge's _ZTV15dScMgSnowball_c), the tracker at 0x471c, mModel,
   and the three element arrays through __cxa_vec_ctor, in the order ~dScMgSnowball_c unwinds them. */
dScMgSnowball_c::dScMgSnowball_c() : mBallBmd(0) {}

/* SnowSpray's empty inline constructor (dScMgSnowball_c.h), emitted here. */

void dScMgSnowball_c::Bit_DrawAll() {
    int i;
    for (i = 0; i < BIT_NUM; i++) {
        if (mBits[i].visible != 0) {
            int bb = mBits[i].x >> 12;
            int cc = (mBits[i].y - mScroll.y) >> 12;
            Mg_RenderSubSpriteMtx(sSnowballBitSprites[mBits[i].spriteA], bb, cc, 0);
            DrawOamSprite(sSnowballBitSprites[mBits[i].spriteB], bb, cc, 0);
        }
    }
}

void dScMgSnowball_c::Bit_StateFallSlowDown(int idx) {
    if (mBits[idx].fallTimer != 0) {
        mBits[idx].fallTimer--;
        if ((s16)mBits[idx].fallTimer < 0)
            mBits[idx].fallTimer = 0;
        return;
    }
    if (mBits[idx].vy > SNOWBALL_BIT_FALL_MIN) {
        mBits[idx].vy -= SNOWBALL_BIT_FALL_STEP;
        if ((s16)mBits[idx].vy < SNOWBALL_BIT_FALL_MIN)
            mBits[idx].vy = SNOWBALL_BIT_FALL_MIN;
        return;
    }
    mBits[idx].fallState = BIT_FALL_START;
}

void dScMgSnowball_c::Bit_StateFallSpeedUp(int idx) {
    if (mBits[idx].fallSpeed > mBits[idx].vy) {
        mBits[idx].vy += SNOWBALL_BIT_FALL_STEP;
        if (mBits[idx].fallSpeed > mBits[idx].vy)
            mBits[idx].vy = mBits[idx].fallSpeed;
    }
    if (mBits[idx].fallTimer != 0) {
        mBits[idx].fallTimer--;
        if ((s16)mBits[idx].fallTimer < 0)
            mBits[idx].fallTimer = 0;
        return;
    }
    mBits[idx].fallState = BIT_FALL_SLOW_DOWN;
    mBits[idx].fallTimer = (u8)(MgRandom(SNOWBALL_BIT_TIME_SPREAD) + SNOWBALL_BIT_TIME_BASE);
}

void dScMgSnowball_c::Bit_StateFallStart(int i) {
    mBits[i].vy = 0;
    mBits[i].fallSpeed = (MgRandom(SNOWBALL_BIT_FALL_SPREAD) << 4) + SNOWBALL_BIT_FALL_BASE;
    mBits[i].fallState = BIT_FALL_SPEED_UP;
    mBits[i].fallTimer = (u8)(MgRandom(SNOWBALL_BIT_TIME_SPREAD) + SNOWBALL_BIT_TIME_BASE);
}

void dScMgSnowball_c::BitA_StateDriftStop(int idx) {
    mBits[idx].x += mBits[idx].vx;
    mBits[idx].y += mBits[idx].vy;
    if (mBits[idx].holdTimer != 0) {
        mBits[idx].driftTimer--;
        if ((s16)mBits[idx].driftTimer < 0)
            mBits[idx].driftTimer = 0;
        return;
    }
    if (mBits[idx].vx > 0) {
        mBits[idx].vx -= SNOWBALL_BIT_A_STEP;
        if ((s16)mBits[idx].vx < 0)
            mBits[idx].vx = 0;
        return;
    }
    if (mBits[idx].vx < 0) {
        mBits[idx].vx += SNOWBALL_BIT_A_STEP;
        if (mBits[idx].vx > 0)
            mBits[idx].vx = 0;
        return;
    }
    mBits[idx].driftState = BIT_DRIFT_PAUSE;
}

void dScMgSnowball_c::BitA_StateDriftLeft(int i) {
    mBits[i].x += mBits[i].vx;
    mBits[i].y += mBits[i].vy;
    if (mBits[i].holdTimer != 0) {
        mBits[i].holdTimer--;
        if ((s16)mBits[i].holdTimer < 0)
            mBits[i].holdTimer = 0;
        return;
    }
    if (mBits[i].vx > -SNOWBALL_BIT_A_MAX_VX) {
        mBits[i].vx -= SNOWBALL_BIT_A_STEP;
        if (mBits[i].vx <= -SNOWBALL_BIT_A_MAX_VX)
            mBits[i].vx = SNOWBALL_BIT_A_MAX_VX;
    }
    if (mBits[i].driftTimer != 0) {
        mBits[i].driftTimer--;
        if ((s16)mBits[i].driftTimer < 0)
            mBits[i].driftTimer = 0;
        return;
    }
    mBits[i].driftState = BIT_DRIFT_STOP;
    mBits[i].driftTimer = (u8)(MgRandom(SNOWBALL_BIT_TIME_SPREAD) + SNOWBALL_BIT_TIME_BASE);
}

void dScMgSnowball_c::BitA_StateDriftRight(int index) {
    mBits[index].x += mBits[index].vx;
    mBits[index].y += mBits[index].vy;
    if (mBits[index].holdTimer != 0) {
        mBits[index].holdTimer--;
        if ((s16)mBits[index].holdTimer < 0)
            mBits[index].holdTimer = 0;
        return;
    }
    if (mBits[index].vx < SNOWBALL_BIT_A_MAX_VX) {
        mBits[index].vx += SNOWBALL_BIT_A_STEP;
        if (mBits[index].vx >= SNOWBALL_BIT_A_MAX_VX)
            mBits[index].vx = SNOWBALL_BIT_A_MAX_VX;
    }
    if (mBits[index].driftTimer != 0) {
        mBits[index].driftTimer--;
        if ((s16)mBits[index].driftTimer < 0)
            mBits[index].driftTimer = 0;
        return;
    }
    mBits[index].driftState = BIT_DRIFT_STOP;
    mBits[index].driftTimer = (u8)(MgRandom(SNOWBALL_BIT_TIME_SPREAD) + SNOWBALL_BIT_TIME_BASE);
}

void dScMgSnowball_c::BitA_StatePause(int i) {
    if (mBits[i].holdTimer != 0) {
        mBits[i].holdTimer--;
        if ((s16)mBits[i].holdTimer < 0)
            mBits[i].holdTimer = 0;
        return;
    }
    mBits[i].vx = 0;
    mBits[i].driftState = sSnowballBitAResumeStates[MgRandom(SNOWBALL_BIT_NUM_RESUME)];
    mBits[i].holdTimer = (u8)MgRandom(SNOWBALL_BIT_A_HOLD);
    mBits[i].driftTimer = (u8)(MgRandom(SNOWBALL_BIT_A_DRIFT_SPREAD) + SNOWBALL_BIT_A_DRIFT_BASE);
}

typedef void (dScMgSnowball_c::*SnowballBitStatePmf)(int);
struct SnowballBitStateEntry {
    SnowballBitStatePmf pmf;
};
extern SnowballBitStateEntry sSnowballBitAStateTable[];
extern SnowballBitStateEntry sSnowballBitStateTable[];
/* Through a dScMgSnowball_c * copy of this: bare mBits[i] renumbers @NNN. */
void dScMgSnowball_c::Bit_RunKindA(int i) {
    (this->*sSnowballBitAStateTable[mBits[i].driftState].pmf)(i);
    (this->*sSnowballBitStateTable[mBits[i].fallState].pmf)(i);
}

void dScMgSnowball_c::BitB_StateDriftStop(int i) {
    mBits[i].x += mBits[i].vx;
    mBits[i].y += mBits[i].vy;
    if (mBits[i].vx > 0) {
        mBits[i].vx -= SNOWBALL_BIT_B_STEP;
        if ((s16)mBits[i].vx < 0)
            mBits[i].vx = 0;
    } else if (mBits[i].vx < 0) {
        mBits[i].vx += SNOWBALL_BIT_B_STEP;
        if (mBits[i].vx > 0)
            mBits[i].vx = 0;
    } else {
        mBits[i].driftState = BIT_DRIFT_PAUSE;
    }
}

void dScMgSnowball_c::BitB_StateDriftLeft(int idx) {
    mBits[idx].x += mBits[idx].vx;
    mBits[idx].y += mBits[idx].vy;
    if (mBits[idx].holdTimer != 0) {
        mBits[idx].holdTimer--;
        if ((s16)mBits[idx].holdTimer < 0)
            mBits[idx].holdTimer = 0;
        return;
    }
    if (mBits[idx].vx > -SNOWBALL_BIT_B_MAX_VX) {
        mBits[idx].vx -= SNOWBALL_BIT_B_STEP;
        if (mBits[idx].vx <= -SNOWBALL_BIT_B_MAX_VX)
            mBits[idx].vx = SNOWBALL_BIT_B_MAX_VX;
    }
    if (mBits[idx].driftTimer != 0) {
        mBits[idx].driftTimer--;
        if ((s16)mBits[idx].driftTimer < 0)
            mBits[idx].driftTimer = 0;
        return;
    }
    mBits[idx].driftState = BIT_DRIFT_STOP;
}

void dScMgSnowball_c::BitB_StateDriftRight(int index) {
    mBits[index].x += mBits[index].vx;
    mBits[index].y += mBits[index].vy;
    if (mBits[index].holdTimer != 0) {
        mBits[index].holdTimer--;
        if ((s16)mBits[index].holdTimer < 0)
            mBits[index].holdTimer = 0;
        return;
    }
    if (mBits[index].vx < SNOWBALL_BIT_B_MAX_VX) {
        mBits[index].vx += SNOWBALL_BIT_B_STEP;
        if (mBits[index].vx >= SNOWBALL_BIT_B_MAX_VX)
            mBits[index].vx = SNOWBALL_BIT_B_MAX_VX;
    }
    if (mBits[index].driftTimer != 0) {
        mBits[index].driftTimer--;
        if ((s16)mBits[index].driftTimer < 0)
            mBits[index].driftTimer = 0;
        return;
    }
    mBits[index].driftState = BIT_DRIFT_STOP;
}

void dScMgSnowball_c::BitB_StatePause(int idx) {
    if (mBits[idx].holdTimer != 0) {
        mBits[idx].holdTimer--;
        if ((s16)mBits[idx].holdTimer < 0)
            mBits[idx].holdTimer = 0;
        return;
    }
    mBits[idx].vx = 0;
    mBits[idx].vy = (MgRandom(SNOWBALL_BIT_B_VY_SPREAD) << 4) + SNOWBALL_BIT_B_VY_BASE;
    mBits[idx].driftState = sSnowballBitBResumeStates[MgRandom(SNOWBALL_BIT_NUM_RESUME)];
    mBits[idx].holdTimer = (u8)MgRandom(SNOWBALL_BIT_B_HOLD);
    mBits[idx].driftTimer = (u8)(MgRandom(SNOWBALL_BIT_B_DRIFT_SPREAD) + SNOWBALL_BIT_B_DRIFT_BASE);
}

typedef void (dScMgSnowball_c::*SnowballBitBStatePmf)(int);
extern "C" SnowballBitBStatePmf sSnowballBitBStateTable[];

void dScMgSnowball_c::Bit_RunKindB(int idx) {
    (this->*sSnowballBitBStateTable[mBits[idx].driftState])(idx);
}

void dScMgSnowball_c::Bit_PickKind(int idx) {
    unsigned int v = MgRandom(SNOWBALL_BIT_KIND_ROLL);
    int b = 0;
    if (v == SNOWBALL_BIT_KIND_B_ROLL)
        b = 1;
    mBits[idx].kind = sSnowballBitKinds[b];
    mBits[idx].driftState = BIT_DRIFT_PAUSE;
}

typedef void (dScMgSnowball_c::*SnowballBitKindPmf)(int);

extern "C" SnowballBitKindPmf sSnowballBitKindTable[];

void dScMgSnowball_c::Bit_UpdateAll() {
    int i;
    for (i = 0; i < BIT_NUM; i++) {
        if (mBits[i].active != 0) {
            (this->*sSnowballBitKindTable[mBits[i].kind])(i);
            if ((mBits[i].y - mScroll.y) >> 12 >= SNOWBALL_BIT_RESPAWN_Y) {
                mBits[i].x = MgRandom(SNOWBALL_BIT_X_COLUMNS) << 15;
                mBits[i].y = mScroll.y - FX32_CONST(8);
                mBits[i].driftState = BIT_DRIFT_PAUSE;
                mBits[i].kind = 0;
                mBits[i].fallState = BIT_FALL_START;
            }
        }
    }
}

/* The y and spriteB draws keep the raw value in `r`: through MgRandom the
 * 0x18 multiplier and this + 0xa000 trade registers (11 words). */
void dScMgSnowball_c::Bit_InitAll() {
    int i;
    int j;
    unsigned int r;
    unsigned int v;
    int q;

    for (i = 0; i < BIT_NUM; i++) {
        mBits[i].x = 0;
        mBits[i].y = 0;
        mBits[i].vx = 0;
        mBits[i].vy = 0;
        mBits[i].holdTimer = 0;
        mBits[i].driftTimer = 0;
        mBits[i].fallTimer = 0;
        mBits[i].active = 0;
        mBits[i].kind = 0;
        mBits[i].driftState = BIT_DRIFT_PAUSE;
        mBits[i].fallState = BIT_FALL_START;
        mBits[i].visible = 0;
        mBits[i].spriteA = 0;
        mBits[i].spriteB = 1;
    }

    for (j = 0; j < BIT_NUM; j++) {
        mBits[j].x = MgRandom(SNOWBALL_BIT_X_COLUMNS) << 15;
        r = RandomIntInternal(&gMinigameRng.value);
        q = (((r >> 16) & SNOWBALL_RAND_MASK) * SNOWBALL_BIT_INIT_ROWS) >> 15;
        mBits[j].y = mScroll.y - FX32_CONST(8) + (q << 15);
        mBits[j].active = 1;
        mBits[j].visible = 1;
        mBits[j].kind = 0;
        mBits[j].driftState = BIT_DRIFT_PAUSE;
        mBits[j].spriteA = MgRandom(SNOWBALL_BIT_NUM_SPRITES);
        r = RandomIntInternal(&gMinigameRng.value);
        v = mBits[j].spriteA + ((((r >> 16) & SNOWBALL_RAND_MASK) * SNOWBALL_BIT_SPRITE_B_SPREAD) >> 15) + 1;
        v = v & SNOWBALL_BYTE_MASK;
        if (v >= SNOWBALL_BIT_NUM_SPRITES)
            v = (v - SNOWBALL_BIT_NUM_SPRITES) & SNOWBALL_BYTE_MASK;
        mBits[j].spriteB = v;
        mBits[j].holdTimer = 0;
    }
}

/* MG_SNOWBALL's base profile, between the PMF descriptors: classInit, then
 * the same priority (0x179, the registry id) in both halfwords. */
dScMgSnowball_c *dScMgSnowball_c_classInit(void);
BaseSpawnInfo<dScMgSnowball_c> g_profile_MG_SNOWBALL = {
    dScMgSnowball_c_classInit,
    0x179,
    0x179,
};

/* Source order is copy order. Each entry is a {function, 0} descriptor;
 * __sinit_d_s_mg_snowball.cpp copies them into the tables. */
extern "C" SnowballBitKindPmf sSnowballBitKindTable[3] = {
    &dScMgSnowball_c::Bit_PickKind,
    &dScMgSnowball_c::Bit_RunKindB,
    &dScMgSnowball_c::Bit_RunKindA,
};
extern "C" SnowballBitBStatePmf sSnowballBitBStateTable[4] = {
    &dScMgSnowball_c::BitB_StatePause,
    &dScMgSnowball_c::BitB_StateDriftRight,
    &dScMgSnowball_c::BitB_StateDriftLeft,
    &dScMgSnowball_c::BitB_StateDriftStop,
};
SnowballBitStateEntry sSnowballBitAStateTable[6] = {
    {&dScMgSnowball_c::BitA_StatePause},
    {&dScMgSnowball_c::BitA_StateDriftRight},
    {&dScMgSnowball_c::BitA_StateDriftLeft},
    {&dScMgSnowball_c::BitA_StateDriftStop},
};
SnowballBitStateEntry sSnowballBitStateTable[3] = {
    {&dScMgSnowball_c::Bit_StateFallStart},
    {&dScMgSnowball_c::Bit_StateFallSpeedUp},
    {&dScMgSnowball_c::Bit_StateFallSlowDown},
};

dScMgSnowball_c *dScMgSnowball_c_classInit(void) {
    return new dScMgSnowball_c;
}
