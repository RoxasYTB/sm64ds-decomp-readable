//cpp
/* Functions run in ROM order under `#pragma defer_codegen off`; do not
 * reorder. The helpers are all dScMgCurling_c members: the state tables
 * call them through pointers to member, the rest with the scene as r0.
 *
 * Leftovers, each kept because the plain spelling changes codegen:
 * - Stone_Slide keeps its angle/speed/position pointer temporaries; the
 *   angle and speed ones stay `&mStone[0].f + offset`, since
 *   &mStone[idx] moves their address math.
 * - ResolveStoneCollision indexes the sine table by hand; FX_SinIdx and
 *   FX_CosIdx there reallocate registers across the function.
 */
/* Runtime asset handles resolved through the overlay 0 file table. */
enum dScMgCurling_c_AssetId {
    ASSET_D_2D_MG_BG_CURLING1_LEFT_NSC_BIN = 0x002d,
    ASSET_D_2D_MG_BG_CURLING1_NCL_BIN = 0x002f,
    ASSET_D_2D_MG_BG_CURLING1_NSC_BIN = 0x0030,
    ASSET_D_2D_MG_BG_CURLING1_RIGHT_NSC_BIN = 0x0031,
    ASSET_D_2D_MG_BG_CURLING2_NCL_BIN = 0x0033,
    ASSET_D_2D_MG_BG_CURLING2_NSC_BIN = 0x0034,
    ASSET_D_2D_MG_CURLING_NCG_BIN = 0x00c7,
    ASSET_D_2D_MG_CURLING_NCL_BIN = 0x00c8
};

#pragma defer_codegen off

#include "types.h"
#include "nitro/hw/registers.h"
#include "dScMgCurling_c.h"
#include "OamAttr.h"
#include "SpawnInfo.h"
#include "PlayerInput.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "nitro/gx/g2.h"
#include "LevelRng.h"
#include "math/CalcLib.h"
#include "nitro/gx/gx_bgcnt.h"
#include "nitro/gx/gx_load.h"
#include "sound_data.h"

/* mSwingState: a drag stroke is ready to sound, has reversed, or is under way */
#define CURLING_NUM_THROWS      5 /* stones a player throws */
#define CURLING_NUM_HOUSES      3
#define CURLING_NONE            0xff
#define CURLING_STATE_DELAY     64
#define CURLING_RESULT_DELAY    128
#define CURLING_SCORE_DELAY     192
#define CURLING_MAX_VOLUME      0x7f
#define CURLING_HALF_VOLUME     0x3f
#define CURLING_BIT_TIMER_RANGE 32 /* falling/drifting snow bits: timers are CURL_RAND(range) + base frames */
#define CURLING_BIT_TIMER_BASE  32
#define CURLING_BIT_DRAG        8  /* vx loses this much per frame while a bit settles */
#define CURLING_BIT_NUM_DRIFT_STATES 2 /* entries in sCurlingBitAStates / sCurlingBitBStates */
#define CURLING_BIT_HOLD_RANGE  16
#define CURLING_BIT_RESPAWN_Y   0xc8 /* a bit that falls past this y (px) restarts above the screen */
#define CURLING_BIT_NUM_SPRITES 5
#define CURLING_AIM_MARKER_ORIGIN_X 32 /* px from the aim point to the marker sprite origin */
#define CURLING_AIM_MARKER_ORIGIN_Y 8
#define CURLING_SWING_REVERSE_PX 10 /* stroke reversal needs a vertical move this long */
#define CURLING_SWING_SOUND_FRAMES 6 /* mSwingTimer after the grab sound */
#define CURLING_BIT_FALL_SPEED_RANGE 16  /* a falling bit's speed is random in this range (<< 4) above its base */
#define CURLING_BIT_DRIFT_SPEED_RANGE 32 /* a drifting bit's likewise */
#define CURLING_BIT_HOLD_GROUP_MASK 7    /* bits are started in groups of 8, 64 frames apart... */
#define CURLING_BIT_HOLD_JITTER 48       /* ...each group member jittered by up to this */
#define CURLING_SWING_SPEED_GAIN 9       /* the swing speed is the pointer's travel times this */
#define CURLING_SHADOW_PRIORITY 2        /* OAM priority of the shadow sprites (the stones' own is 1) */
#define CURLING_SLIDE_MARGIN 0x20        /* px past a slide zone's edge where its friction applies */
#define CURLING_GLIDE_PARAM_MAX 0xfa     /* the glide loop's sixth argument runs 0 .. -0xfa as the stone's speed >> 8 runs 0 .. CURLING_GLIDE_SPEED_FULL */
#define CURLING_GLIDE_SPEED_FULL 0xc0
#define CURLING_GLIDE_TRACK 7            /* track argument of the stone-glide loop */
#define CURLING_SHADOW_DY       8  /* the shadow sprite sits this many px below the stone */
#define CURLING_STONE_MIN_X     0xe  /* a dragged stone is kept within x [14, 242] px */
#define CURLING_STONE_MAX_X     0xf2
#define CURLING_MAX_SWING_SPEED 0xc000
#define CURLING_MIN_FRICTION    0x1c   /* the slowest speed loss per frame while sliding */
#define CURLING_MIN_EDGE_FRICTION 0x180 /* the same near the near edge, on the sin > 0 side */
#define CURLING_HIT_TRACK       5  /* track argument of the stone-hit sound */
#define CURLING_BG2_PRIORITY    2

/* Points by distance (px) from the house center. */
#define CURLING_RING_BULLSEYE   8
#define CURLING_RING_INNER      0x18
#define CURLING_RING_MIDDLE     0x28
#define CURLING_RING_OUTER      0x38
#define CURLING_POINTS_BULLSEYE 1000
#define CURLING_POINTS_INNER    500
#define CURLING_POINTS_MIDDLE   300
#define CURLING_POINTS_OUTER    100

/* Stone geometry, px: stones closer than the diameter collide and are pushed apart. */
#define CURLING_STONE_DIAMETER   0x18
#define CURLING_STONE_SEPARATION 0x1a
#define CURLING_STONE_RADIUS     0xc
#define CURLING_SHEET_W          0x100
#define CURLING_SHEET_TOP        0xe0
#define CURLING_SHEET_BOTTOM     0xc0
#define CURLING_GRAB_HALF_W      0x2e /* a touch this close to the stone grabs it */
#define CURLING_GRAB_HALF_H      0x14

/* Screen layout, px. */
#define CURLING_COUNT_X          0x80
#define CURLING_COUNT_Y          0x60
#define CURLING_LEFT_STONE_Y     176
#define CURLING_LEFT_SHADOW_Y    184

/* Resource loading and blending. */
#define CURLING_BLEND_PLANE2_MAIN 0xd
#define CURLING_BLEND_PLANE2_SUB  4
#define CURLING_BLEND_EV1         2
#define CURLING_BLEND_EV2         0x10
#define CURLING_BG_PLTT_OFFSET    0x60
#define CURLING_BG_PLTT_BYTES     0x1a0
#define CURLING_SCREEN_BYTES      0x800 /* one 32x32 BG screen */
#define CURLING_OBJ_PLTT_BYTES    0x100
#define CURLING_TOP_SCREEN_Y_OFFSET 0x20

#define CURLING_SWING_READY    0
#define CURLING_SWING_REVERSED 1
#define CURLING_SWING_STROKE   2

/* Size of mBit[] */
#define CURLING_BIT_COUNT 50

/* Indices into sCurlingStoneTable, named after the state each row runs. */
#define CURLING_STONE_WAIT_RELEASE 0
#define CURLING_STONE_SLIDE        1
#define CURLING_STONE_COLLIDE      2
#define CURLING_STONE_DRAG         3

/* Indices into sCurlingSceneTable, named after the state each row runs. */
#define CURLING_SCENE_START_ROUND 0
#define CURLING_SCENE_PLAY        1
#define CURLING_SCENE_SCORE       2
#define CURLING_SCENE_END         3
#define CURLING_SCENE_IDLE        4


/* mBit[].driftState: indices into sCurlingBitAStateTable and sCurlingBitBStateTable,
   which have the same four rows. */
#define BIT_DRIFT_PAUSE 0
#define BIT_DRIFT_RIGHT 1
#define BIT_DRIFT_LEFT  2
#define BIT_DRIFT_STOP  3

/* Indices into sCurlingBitStateTable, named after the state each row runs. */
#define BIT_FALL_START     0
#define BIT_FALL_SPEED_UP  1
#define BIT_FALL_SLOW_DOWN 2


/* The state handler shapes the pointer-to-member tables hold. */
typedef void (dScMgCurling_c::*PMF)(int);
typedef void (dScMgCurling_c::*PMF0)();

/* A random integer in [0, n): the top 15 bits of the minigame generator,
   scaled. */
#define CURL_RAND(n) (((((u32)RandomIntInternal(&gMinigameRng.value) >> 16) & 0x7fff) * (n)) >> 15)

/* Everything this file calls or reads. Class members cannot go inside an
 * `extern "C"` block, so the C-linkage names are collected here in one. */
extern "C" {

extern int Mg_GetSubmittedScore(void);
extern void Mg_RenderSubSpriteMtx(OamAttr *a, int b, int c, Matrix2x2 *matrix);
extern void Mg_RenderSpriteBoth(OamAttr *a, int b, int c, int d, int e);
extern void Mg_DrawNumberRotated(int a1, int a2, int a3, int a4, int a5, int a6, u16 a7);
extern void Mg_DrawBigNumber(int a1, int a2, int num, int a4, int a5, int sel, int idx);
extern void PlayBank2AtScreenX(int a, int b);
struct Matrix2x2;
extern void DrawOamSprite(OamAttr *attr, int x, int y, Matrix2x2 *mtx);
extern void RenderOamBothScreens(void *a0, int a1, int a2, int a3, int a4, Matrix2x2 *a5);
extern int Mg_IsNewRecord(void);
extern void Mg_SetSharedState(int state);
extern void Mg_SubmitScore(int score);
extern int Mg_GetTopRecord(void);
extern void Mg_DrawTopLeftCounter(int self);
extern void *Ov004_LoadFileByPath(const char *path);
extern void Mg_SetTopScreenYOffset(int a);

extern void DecompressLZ16(const void *src, void *dst);
extern void *LoadFile(int handle);
extern void Deallocate(void *ptr);
extern void Ov004_Deallocate(void *p);

extern const unsigned char sCurlingBitAStates[2] = {1, 2};
extern const unsigned char sCurlingBitBStates[2] = {1, 2};
extern const u8 sCurlingScoreDelays[5] = {120, 96, 72, 48, 24};
extern const int sCurlingBitKinds[2] = {1, 2};
extern const int sCurlingStonesLeftX[4] = {16, 48, 208, 240};
extern const int sCurlingSlideZoneEdges[5] = {160, 128, 96, 64, 32};
extern const int sCurlingSlideShiftLeft[5] = {4, 5, 6, 7, 8};
extern const int sCurlingSlideShiftRight[5] = {8, 7, 6, 6, 4};
extern const int sCurlingSlideMinLeft[5] = {384, 320, 256, 192, 128};
extern const int sCurlingSlideMinRight[5] = {128, 192, 256, 320, 384};
extern const int sCurlingHouseSpots[6] = {128, 96, 56, 56, 200, 56};
extern OamAttr *sCurlingBitSprites[];
extern OamAttr sCurlingAimMarkerSprites[];
extern unsigned char gMainScreenLayers;
extern unsigned char gSubScreenLayers;
extern char sCurlingMgDirPath;
extern char sCurlingBgCurling2NcgPath;
/* The six state tables, filled at startup by the ov006 static init. */
extern PMF0 sCurlingAimTable[];
extern PMF sCurlingBitKindTable[];
extern PMF sCurlingBitStateTable[];
extern PMF sCurlingBitBStateTable[];
extern PMF sCurlingStoneTable[];
extern PMF sCurlingBitAStateTable[];
extern PMF0 sCurlingSceneTable[];

} /* extern "C" */

/* The stones-left icon: the stone body and the shadow drawn under it. */
OamAttr sCurlingStoneLeftSprite = {0x00f0, 0x81f0, 0x2000, 0x0000};
OamAttr sCurlingStoneLeftShadowSprite = {0x04f0, 0x81f0, 0x3404, 0x0000};

extern int ScreenXToPan(int a);
extern void PlayBank2WithTrackParams(int a0, int a1, int a2, int a3, int s0);
extern int Sound_KeepLoopingWithTrackParams(int a, int b, int c, int d, int e, int f, int g, short h);

namespace cstd {
s16 atan2(s32, s32);
int sqrt(u64 value);
}
namespace Sound {
u32 PlayBank2_2D(u32 id);
}

dScMgCurling_c::~dScMgCurling_c() {}
/* Draws the falling bits. The functions after this one are the bits'
 * states: each field is 0x24 * index past its base offset. */
void dScMgCurling_c::Bit_DrawAll() {
    int i;
    for (i = 0; i < CURLING_BIT_COUNT; i++) {
        if (mBit[i].visible) {
            int x = mBit[i].x >> 0xc;
            int y = mBit[i].y >> 0xc;
            Mg_RenderSubSpriteMtx(sCurlingBitSprites[mBit[i].spriteA], x, y, 0);
            DrawOamSprite(sCurlingBitSprites[mBit[i].spriteB], x, y, 0);
        }
    }
}

void dScMgCurling_c::Bit_StateFallSlowDown(int index) {
    if (mBit[index].fallTimer != 0) {
        mBit[index].fallTimer--;
        if ((s16)mBit[index].fallTimer < 0)
            mBit[index].fallTimer = 0;
        return;
    }
    if (mBit[index].vy > FX32_CONST(0.0625)) {
        mBit[index].vy -= FX32_CONST(0.00390625);
        if ((s16)mBit[index].vy < FX32_CONST(0.0625))
            mBit[index].vy = FX32_CONST(0.0625);
        return;
    }
    mBit[index].fallState = BIT_FALL_START;
}

void dScMgCurling_c::Bit_StateFallSpeedUp(int index) {
    if (mBit[index].fallSpeed > mBit[index].vy) {
        mBit[index].vy += FX32_CONST(0.00390625);
        if (mBit[index].fallSpeed > mBit[index].vy)
            mBit[index].vy = mBit[index].fallSpeed;
    }
    if (mBit[index].fallTimer != 0) {
        mBit[index].fallTimer--;
        if ((s16)mBit[index].fallTimer < 0)
            mBit[index].fallTimer = 0;
        return;
    }
    mBit[index].fallState = BIT_FALL_SLOW_DOWN;
    mBit[index].fallTimer = (u8)(CURL_RAND(CURLING_BIT_TIMER_RANGE) + CURLING_BIT_TIMER_BASE);
}

void dScMgCurling_c::Bit_StateFallStart(int index) {
    mBit[index].vy = 0;
    mBit[index].fallSpeed = (CURL_RAND(CURLING_BIT_FALL_SPEED_RANGE) << 4) + FX32_CONST(0.1875);
    mBit[index].fallState = BIT_FALL_SPEED_UP;
    mBit[index].fallTimer = (u8)(CURL_RAND(CURLING_BIT_TIMER_RANGE) + CURLING_BIT_TIMER_BASE);
}

void dScMgCurling_c::BitA_StateDriftStop(int index) {
    mBit[index].x += mBit[index].vx;
    mBit[index].y += mBit[index].vy;
    if (mBit[index].holdTimer != 0) {
        mBit[index].driftTimer--;
        if ((s16)mBit[index].driftTimer < 0)
            mBit[index].driftTimer = 0;
        return;
    }
    if (mBit[index].vx > 0) {
        mBit[index].vx -= CURLING_BIT_DRAG;
        if ((s16)mBit[index].vx < 0)
            mBit[index].vx = 0;
        return;
    }
    if (mBit[index].vx < 0) {
        mBit[index].vx += CURLING_BIT_DRAG;
        if (mBit[index].vx > 0)
            mBit[index].vx = 0;
        return;
    }
    mBit[index].driftState = BIT_DRIFT_PAUSE;
}

void dScMgCurling_c::BitA_StateDriftLeft(int index) {
    mBit[index].x += mBit[index].vx;
    mBit[index].y += mBit[index].vy;
    if (mBit[index].holdTimer != 0) {
        mBit[index].holdTimer--;
        if ((s16)mBit[index].holdTimer < 0)
            mBit[index].holdTimer = 0;
        return;
    }
    if (mBit[index].vx > -FX32_CONST(0.1875)) {
        mBit[index].vx -= CURLING_BIT_DRAG;
        if (mBit[index].vx <= -FX32_CONST(0.1875))
            mBit[index].vx = FX32_CONST(0.1875);
    }
    if (mBit[index].driftTimer != 0) {
        mBit[index].driftTimer--;
        if ((s16)mBit[index].driftTimer < 0)
            mBit[index].driftTimer = 0;
        return;
    }
    mBit[index].driftState = BIT_DRIFT_STOP;
    mBit[index].driftTimer = (u8)(CURL_RAND(CURLING_BIT_TIMER_RANGE) + CURLING_BIT_TIMER_BASE);
}

void dScMgCurling_c::BitA_StateDriftRight(int index) {
    mBit[index].x += mBit[index].vx;
    mBit[index].y += mBit[index].vy;
    if (mBit[index].holdTimer != 0) {
        mBit[index].holdTimer--;
        if ((s16)mBit[index].holdTimer < 0)
            mBit[index].holdTimer = 0;
        return;
    }
    if (mBit[index].vx < FX32_CONST(0.1875)) {
        mBit[index].vx += CURLING_BIT_DRAG;
        if (mBit[index].vx >= FX32_CONST(0.1875))
            mBit[index].vx = FX32_CONST(0.1875);
    }
    if (mBit[index].driftTimer != 0) {
        mBit[index].driftTimer--;
        if ((s16)mBit[index].driftTimer < 0)
            mBit[index].driftTimer = 0;
        return;
    }
    mBit[index].driftState = BIT_DRIFT_STOP;
    mBit[index].driftTimer = (u8)(CURL_RAND(CURLING_BIT_TIMER_RANGE) + CURLING_BIT_TIMER_BASE);
}

void dScMgCurling_c::BitA_StatePause(int index) {
    if (mBit[index].holdTimer != 0) {
        mBit[index].holdTimer--;
        if ((s16)mBit[index].holdTimer < 0)
            mBit[index].holdTimer = 0;
        return;
    }
    mBit[index].vx = 0;
    mBit[index].driftState = sCurlingBitAStates[CURL_RAND(CURLING_BIT_NUM_DRIFT_STATES)];
    mBit[index].holdTimer = (u8)CURL_RAND(CURLING_BIT_HOLD_RANGE);
    mBit[index].driftTimer = (u8)(CURL_RAND(64) + 96) /* frames the paused bit drifts for */;
}

void dScMgCurling_c::Bit_RunKindA(int index) {
    (this->*sCurlingBitAStateTable[mBit[index].driftState])(index);
    (this->*sCurlingBitStateTable[mBit[index].fallState])(index);
}

void dScMgCurling_c::BitB_StateDriftStop(int index) {
    mBit[index].x += mBit[index].vx;
    mBit[index].y += mBit[index].vy;
    if (mBit[index].vx > 0) {
        mBit[index].vx -= FX32_CONST(0.0078125);
        if ((s16)mBit[index].vx < 0)
            mBit[index].vx = 0;
    } else if (mBit[index].vx < 0) {
        mBit[index].vx += FX32_CONST(0.0078125);
        if (mBit[index].vx > 0)
            mBit[index].vx = 0;
    } else {
        mBit[index].driftState = BIT_DRIFT_PAUSE;
    }
}

void dScMgCurling_c::BitB_StateDriftLeft(int index) {
    mBit[index].x += mBit[index].vx;
    mBit[index].y += mBit[index].vy;
    if (mBit[index].holdTimer != 0) {
        mBit[index].holdTimer--;
        if ((s16)mBit[index].holdTimer < 0)
            mBit[index].holdTimer = 0;
        return;
    }
    if (mBit[index].vx > -FX32_CONST(0.25)) {
        mBit[index].vx -= FX32_CONST(0.0078125);
        if (mBit[index].vx <= -FX32_CONST(0.25))
            mBit[index].vx = FX32_CONST(0.25);
    }
    if (mBit[index].driftTimer != 0) {
        mBit[index].driftTimer--;
        if ((s16)mBit[index].driftTimer < 0)
            mBit[index].driftTimer = 0;
        return;
    }
    mBit[index].driftState = BIT_DRIFT_STOP;
}

void dScMgCurling_c::BitB_StateDriftRight(int index) {
    mBit[index].x += mBit[index].vx;
    mBit[index].y += mBit[index].vy;
    if (mBit[index].holdTimer != 0) {
        mBit[index].holdTimer--;
        if ((s16)mBit[index].holdTimer < 0)
            mBit[index].holdTimer = 0;
        return;
    }
    if (mBit[index].vx < FX32_CONST(0.25)) {
        mBit[index].vx += FX32_CONST(0.0078125);
        if (mBit[index].vx >= FX32_CONST(0.25))
            mBit[index].vx = FX32_CONST(0.25);
    }
    if (mBit[index].driftTimer != 0) {
        mBit[index].driftTimer--;
        if ((s16)mBit[index].driftTimer < 0)
            mBit[index].driftTimer = 0;
        return;
    }
    mBit[index].driftState = BIT_DRIFT_STOP;
}

void dScMgCurling_c::BitB_StatePause(int idx) {
    if (mBit[idx].holdTimer != 0) {
        mBit[idx].holdTimer--;
        if ((s16)mBit[idx].holdTimer < 0)
            mBit[idx].holdTimer = 0;
        return;
    }
    mBit[idx].vx = 0;
    mBit[idx].vy = (CURL_RAND(CURLING_BIT_DRIFT_SPEED_RANGE) << 4) + FX32_CONST(0.375);
    mBit[idx].driftState = sCurlingBitBStates[CURL_RAND(CURLING_BIT_NUM_DRIFT_STATES)];
    mBit[idx].holdTimer = (u8)CURL_RAND(CURLING_BIT_HOLD_RANGE);
    mBit[idx].driftTimer = (u8)(CURL_RAND(48) + 48) /* frames the paused bit drifts for */;
}

void dScMgCurling_c::Bit_RunKindB(int idx) {
    (this->*sCurlingBitBStateTable[mBit[idx].driftState])(idx);
}

void dScMgCurling_c::Bit_PickKind(int idx) {
    unsigned pick = CURL_RAND(8); /* roll 0..7 */
    int k = 0;
    if (pick == 5) /* only a roll of 5 selects the second entry of sCurlingBitKinds */
        k = 1;
    mBit[idx].kind = sCurlingBitKinds[k];
    mBit[idx].driftState = BIT_DRIFT_PAUSE;
}

void dScMgCurling_c::Bit_UpdateAll() {
    int i;
    for (i = 0; i < CURLING_BIT_COUNT; i++) {
        if (mBit[i].active != 0) {
            (this->*sCurlingBitKindTable[mBit[i].kind])(i);
            if ((mBit[i].y >> 12) >= CURLING_BIT_RESPAWN_Y) {
                mBit[i].x = CURL_RAND(32) << 15; /* x = random column of 8 px, in 20.12 */
                mBit[i].y = -FX32_CONST(8);
                mBit[i].driftState = BIT_DRIFT_PAUSE;
                mBit[i].kind = 0;
                mBit[i].fallState = BIT_FALL_START;
            }
        }
    }
}

/* Clear every bit, then seed it: active, a random x, two sprite indices
 * (the second is the first plus one to four, modulo five) and a y spread
 * over the screen. The first x, the y at -0x8000 and the first holdTimer
 * store are overwritten a few lines later; those dead stores are the ROM's. */
void dScMgCurling_c::Bit_InitAll() {
    int i;
    unsigned int v;

    for (i = 0; i < CURLING_BIT_COUNT; i++) {
        mBit[i].x = 0;
        mBit[i].y = 0;
        mBit[i].vx = 0;
        mBit[i].vy = 0;
        mBit[i].holdTimer = 0;
        mBit[i].driftTimer = 0;
        mBit[i].fallTimer = 0;
        mBit[i].active = 0;
        mBit[i].kind = 0;
        mBit[i].driftState = BIT_DRIFT_PAUSE;
        mBit[i].fallState = BIT_FALL_START;
        mBit[i].visible = 0;
        mBit[i].spriteA = 0;
        mBit[i].spriteB = 1;
    }

    for (i = 0; i < CURLING_BIT_COUNT; i++) {
        mBit[i].x = CURL_RAND(32) << 15; /* x = random column of 8 px, in 20.12 */
        mBit[i].y = -FX32_CONST(8);
        mBit[i].active = 1;
        mBit[i].visible = 1;
        mBit[i].kind = 0;
        mBit[i].driftState = BIT_DRIFT_PAUSE;

        mBit[i].spriteA = CURL_RAND(CURLING_BIT_NUM_SPRITES);

        v = mBit[i].spriteA + CURL_RAND(CURLING_BIT_NUM_SPRITES - 1) + 1;
        v = v & 0xff; // wraps like a u8
        if (v >= CURLING_BIT_NUM_SPRITES)
            v = (v - CURLING_BIT_NUM_SPRITES) & 0xff; /* a sprite different from spriteA */
        mBit[i].spriteB = (char)v;

        mBit[i].holdTimer = (short)(((i & CURLING_BIT_HOLD_GROUP_MASK) << 6) + CURL_RAND(CURLING_BIT_HOLD_JITTER));

        mBit[i].x = CURL_RAND(32) << 15; /* x = random column of 8 px, in 20.12 */

        mBit[i].y = ((CURL_RAND(26) << 3) - 8) << 0xc; /* y: random row of 8 px above the screen top, 26 rows */
        mBit[i].holdTimer = 0;
    }
}

void dScMgCurling_c::Popup_DrawAll() {
    int i;
    for (i = 0; i < CURLING_NUM_THROWS; i++) {
        if (mPopup[i].shown != 0) {
            Mg_DrawBigNumber(mPopup[i].x >> 12, mPopup[i].y >> 12, mPopup[i].points, -1, -1, 0, 0);
        }
    }
    if (mRoundOver != 0) {
        int r = Mg_GetSubmittedScore();
        Mg_DrawNumberRotated(CURLING_COUNT_X, CURLING_COUNT_Y, r, 1, 0, FX32_CONST(0.5), 0);
    }
}

void dScMgCurling_c::Popup_UpdateAll() {
    int i;
    for (i = 0; i < CURLING_NUM_THROWS; i++) {
        if (mPopup[i].live == 0)
            continue;
        if (mPopup[i].countdown == 0)
            continue;
        mPopup[i].countdown--;
        if (mPopup[i].countdown != 0)
            continue;
        mPopup[i].shown = 1;
        Sound::PlayBank2_2D(NCS_SE_MGS_TOUCH2);
    }
}

void dScMgCurling_c::ScoreStones() {
    int slot = 0;
    int i, j;

    for (j = 0; j < CURLING_NUM_THROWS; j++) {
        if (mPopup[j].live == 0) {
            slot = j;
            break;
        }
    }

    for (i = 0; i < CURLING_NUM_THROWS; i++) {
        int dx, dz, dist, top;

        if (mStone[i].active == 0)
            continue;
        dx = mStone[i].x - mHouseX;
        dz = mStone[i].y - mHouseY;
        {
            int ax = dx >> 12;
            int az = dz >> 12;
            dist = cstd::sqrt((ax * ax + az * az));
        }
        mPopup[slot].live = 1;
        mPopup[slot].x = mStone[i].x;
        mPopup[slot].y = mStone[i].y + FX32_CONST(1);
        mPopup[slot].countdown = sCurlingScoreDelays[slot];
        if (dist <= CURLING_RING_BULLSEYE)
            mPopup[slot].points = CURLING_POINTS_BULLSEYE;
        else if (dist <= CURLING_RING_INNER)
            mPopup[slot].points = CURLING_POINTS_INNER;
        else if (dist <= CURLING_RING_MIDDLE)
            mPopup[slot].points = CURLING_POINTS_MIDDLE;
        else if (dist <= CURLING_RING_OUTER)
            mPopup[slot].points = CURLING_POINTS_OUTER;
        else
            mPopup[slot].points = 0;
        top = mPopup[slot].y >> 12;
        if (top >= -32 && top <= 8) /* popup y (px) range that gets moved off to -40 */
            mPopup[slot].y = -FX32_CONST(40);
        slot++;
    }
}

/* Draws a sprite at the aimed stone's position (mAimX/mAimY) once the
 * stylus handler has set mAimShown. */
void dScMgCurling_c::DrawAimMarker() {
    if (mAimShown == 0)
        return;
    int x = mAimX;
    int y = mAimY;
    Mg_RenderSpriteBoth(sCurlingAimMarkerSprites, (x >> 12) - CURLING_AIM_MARKER_ORIGIN_X, (y >> 12) - CURLING_AIM_MARKER_ORIGIN_Y, -1, 0);
}

/* Stylus handler for the stone being aimed. While the stylus is down, the
 * touch point plus the grab offset becomes the new position, clamped to the
 * 0x20000..0xe0000 by 0x94000..0xb8000 box; a move under two units is undone.
 * Otherwise it updates the swing tracking (mSwingState), turns the move into
 * an angle at mSwingAng clamped to the lower half turn and averaged with the last
 * one, and folds the move length into mSwingSpeed. With the stylus
 * up, two flags are reset.
 *
 * Shapes that must stay: the touch records are read through a `u8 *` cast;
 * dx is computed before dy with no temporaries; the tail's index `j` is
 * wider than a byte; and dx is halved in place before atan2. Spelled
 * `dx >> 1` at both uses, the two shifts are merged into one, which the
 * ROM does not do. */
void dScMgCurling_c::Aim_Swing() {
    u8 idx;
    int dx, oldx, oldy;
    int diff;
    u16 ang;

    idx = gActivePlayerSlot;
    if (gTouchInfo[idx].held != 0) {
        int dy2, dy;

        u8 bx = gTouchInfo[idx].x;
        u8 by = gTouchInfo[idx].y;

        oldx = mAimX;
        oldy = mAimY;
        mAimX = (bx << 12) + mGrabX;
        mAimY = mGrabY + (by << 12);

        if (mAimY <= FX32_CONST(148))
            mAimY = FX32_CONST(148);
        if (mAimX <= FX32_CONST(32))
            mAimX = FX32_CONST(32);
        if (mAimX >= FX32_CONST(224))
            mAimX = FX32_CONST(224);
        if (mAimY >= FX32_CONST(184))
            mAimY = FX32_CONST(184);

        dx = (mAimX - oldx) >> 12;
        dy = (mAimY - oldy) >> 12;
        dy2 = dy * dy;

        if (cstd::sqrt((dx * dx + dy2)) <= 1) {
            mAimX = oldx;
            mAimY = oldy;
            return;
        }

        diff = (mAimY - mAimHomeY) >> 12;
        if (mSwingState == CURLING_SWING_READY) {
            PlayBank2AtScreenX(NCS_SE_MGT_CUR_TOUCH_BAR, mAimX);
            mSwingState = CURLING_SWING_STROKE;
            mLastSwingDeltaY = (mAimY - mAimHomeY) >> 12;
            mAimHomeY = mAimY;
        } else if (mSwingState == CURLING_SWING_REVERSED) {
            if (mLastSwingDeltaY * diff > 0) {
                if (diff < 0)
                    diff = -diff;
                if (diff >= CURLING_SWING_REVERSE_PX)
                    mSwingState = CURLING_SWING_READY;
            } else {
                mLastSwingDeltaY = diff;
                mAimHomeY = mAimY;
            }
        } else {
            if (mLastSwingDeltaY * diff < 0)
                mSwingState = CURLING_SWING_REVERSED;
            mLastSwingDeltaY = (mAimY - mAimHomeY) >> 12;
            mAimHomeY = mAimY;
        }

        ang = mSwingAng;
        dx >>= 1;
        mSwingAng = cstd::atan2(dy, dx);
        {
            u16 a = mSwingAng;
            if (a <= DEG(180) && a >= DEG(90))
                mSwingAng = DEG(180);
            else if (a <= DEG(90))
                mSwingAng = 0;
        }

        {
            int mag;
            mSwingAng = (u16)((mSwingAng + ang) >> 1);
            mag = cstd::sqrt((dx * dx + dy2)) * CURLING_SWING_SPEED_GAIN;
            mag = (mag << 12) >> 4;
            if (mag >= CURLING_MAX_SWING_SPEED)
                mag = CURLING_MAX_SWING_SPEED;
            if (mag > mSwingSpeed)
                mSwingSpeed = mag;
            {
                int cur = mSwingSpeed;
                if (cur > mag) {
                    mSwingSpeed = mSwingSpeed - ((cur - mag) >> 1);
                }
            }
        }

        {
            int px = mAimX;
            int py = mAimY;
            int j = gActivePlayerSlot;
            u8 jx = gTouchInfo[j].x;
            int ax = (px >> 12) - jx;
            u8 jy = gTouchInfo[j].y;
            int ay = (py >> 12) - jy;
            mGrabX = ax << 12;
            mGrabY = ay << 12;
        }

        return;
    }

    mStylusHeld = 0;
    mAimShown = 1;
}

void dScMgCurling_c::Aim_WaitTouch() {
    int idx;
    int touching = 0;
    int x;
    int y;
    idx = gActivePlayerSlot;
    if (gTouchInfo[idx].held != 0) {
        if (gTouchInfo[idx].edge != 0) {
            touching = 1;
        }
    }
    if (touching == 0) {
        return;
    }
    x = (mAimX >> 0xc) - gTouchInfo[idx].x;
    y = (mAimY >> 0xc) - gTouchInfo[idx].y;
    mGrabX = x << 0xc;
    mGrabY = y << 0xc;
    mStylusHeld = 1;
    mSwingAng = DEG(270);
    if (mSwingTimer == 0) {
        PlayBank2AtScreenX(NCS_SE_MGS_TUKAMU, mAimX);
        mSwingTimer = CURLING_SWING_SOUND_FRAMES;
    }
    mUnusedDragX = 0;
    mUnusedDragY = 0;
    mAimHomeX = mAimX + mGrabX;
    mAimHomeY = mAimY + mGrabY;
    mLastSwingDeltaY = CURLING_NONE;
    mSwingState = CURLING_SWING_READY;
}

void dScMgCurling_c::DrawStonesLeft() {
    int x, y;
    int i;
    int remaining;
    int j;
    for (i = 0; i < CURLING_NUM_THROWS; i++) {
        if (mStone[i].active == 0)
            continue;
        if (mStone[i].dealt == 0)
            continue;
        x = mStone[i].x >> 12;
        y = mStone[i].y >> 12;
        RenderOamBothScreens(&sCurlingStoneLeftSprite, x, y, -1, 1, 0);
        RenderOamBothScreens(&sCurlingStoneLeftShadowSprite, x, y + CURLING_SHADOW_DY, -1, CURLING_SHADOW_PRIORITY, 0);
    }
    remaining = CURLING_NUM_THROWS - mThrown;
    if (remaining < 0)
        remaining = 0;
    j = 0;
    if (remaining > 0) {
        for (; j < remaining; j++) {
            int slotX = sCurlingStonesLeftX[j];
            RenderOamBothScreens(&sCurlingStoneLeftSprite, slotX, CURLING_LEFT_STONE_Y, -1, 1, 0);
            RenderOamBothScreens(&sCurlingStoneLeftShadowSprite, slotX, CURLING_LEFT_SHADOW_Y, -1, CURLING_SHADOW_PRIORITY, 0);
        }
    }
}

/* Stone separation. Stone idx has just moved: the first other active stone
 * within 24 units is pushed out to 26 units along the line between them,
 * then that stone gets the same check once against the rest (with a bump
 * sound). Only one push each way per call.
 *
 * The rotated offsets need separate temporaries, and the inner scan needs
 * its own displacement, distance and angle; sharing the outer ones changes the registers. */
void dScMgCurling_c::SeparateStones(int stoneIndex) {
    int hitIndex;
    int nextIndex;
    int dx;
    int dy;
    int distance;
    u16 contactAngle;

    for (hitIndex = 0; hitIndex < CURLING_NUM_THROWS; hitIndex++) {
        if (mStone[hitIndex].active == 0)
            continue;
        if (stoneIndex == hitIndex)
            continue;
        dx = (mStone[hitIndex].x - mStone[stoneIndex].x) >> 12;
        dy = (mStone[hitIndex].y - mStone[stoneIndex].y) >> 12;
        distance = cstd::sqrt((dx * dx + dy * dy));
        contactAngle = cstd::atan2(dy, dx);
        if (distance > CURLING_STONE_DIAMETER)
            continue;
        {
            int contactCos;
            int contactSin;
            int separationX;
            int separationY;

            contactCos = FX_CosIdx(contactAngle >> 4);
            separationX = FX_MUL(contactCos, CURLING_STONE_SEPARATION);
            mStone[hitIndex].x = mStone[stoneIndex].x + (separationX << 12);
            contactSin = FX_SinIdx(contactAngle >> 4);
            separationY = FX_MUL(contactSin, CURLING_STONE_SEPARATION);
            mStone[hitIndex].y = mStone[stoneIndex].y + (separationY << 12);
            for (nextIndex = 0; nextIndex < CURLING_NUM_THROWS; nextIndex++) {
                int dx2;
                int dy2;
                int nextDistance;
                u16 nextContactAngle;

                if (mStone[nextIndex].active == 0)
                    continue;
                if (hitIndex == nextIndex)
                    continue;
                dx2 = (mStone[nextIndex].x - mStone[hitIndex].x) >> 12;
                dy2 = (mStone[nextIndex].y - mStone[hitIndex].y) >> 12;
                nextDistance = cstd::sqrt((dx2 * dx2 + dy2 * dy2));
                nextContactAngle = cstd::atan2(dy2, dx2);
                if (nextDistance > CURLING_STONE_DIAMETER)
                    continue;
                {
                    int nextContactCos;
                    int nextContactSin;
                    int nextSeparationX;
                    int nextSeparationY;

                    nextContactCos = FX_CosIdx(nextContactAngle >> 4);
                    nextSeparationX = FX_MUL(nextContactCos, CURLING_STONE_SEPARATION);
                    mStone[nextIndex].x = mStone[hitIndex].x + (nextSeparationX << 12);
                    nextContactSin = FX_SinIdx(nextContactAngle >> 4);
                    nextSeparationY = FX_MUL(nextContactSin, CURLING_STONE_SEPARATION);
                    mStone[nextIndex].y = mStone[hitIndex].y + (nextSeparationY << 12);
                    PlayBank2AtScreenX(NCS_SE_MGT_CUR_KORA_CLASH, mStone[stoneIndex].x);
                    return;
                }
            }
            return;
        }
    }
}

/* Stone idx has just moved, so find the first other stone it overlaps and
 * resolve the collision. The two exchange their velocity components along
 * the line between their centres and keep the components across it; the
 * moving stone is then pushed back to one stone width (0x1b000) along that
 * line and clamped to the board, with any overshoot passed on to the stone
 * it hit. Both stones end up moving, the hit stone is flagged fast above
 * 0x3800, and the knock sound plays panned to the x.
 *
 * Shapes that must stay: the contact angle is negated right after atan2,
 * before the velocities are read; the three fields written after a call
 * are reached through pointers taken beside each stone's reads, which puts
 * their addresses in the frame ahead of the temporaries; and the moving
 * stone's new x velocity reuses the outer dx. */
void dScMgCurling_c::ResolveStoneCollision(int stoneIndex) {
    int hitIndex;
    int dx;
    int dy;

    for (hitIndex = 0; hitIndex < CURLING_NUM_THROWS; hitIndex++) {
        if (mStone[hitIndex].active == 0)
            continue;
        if (stoneIndex == hitIndex)
            continue;
        if (mStone[hitIndex].state == CURLING_STONE_WAIT_RELEASE)
            continue;
        if (mStone[hitIndex].state == CURLING_STONE_DRAG)
            continue;
        dx = (mStone[hitIndex].x - mStone[stoneIndex].x) >> 12;
        dy = (mStone[hitIndex].y - mStone[stoneIndex].y) >> 12;
        if (cstd::sqrt((dx * dx + dy * dy)) > CURLING_STONE_DIAMETER)
            continue;
        {
            u16 *pAngle;
            s32 *pSpeed;
            u16 *pHitAngle;
            int movingTangent;
            int angleIndex;
            int contactCos;
            int movingVelocityY;
            int contactSin;
            u16 contactAngle;
            int hitTangent;
            int inverseContactCos;
            int hitResultX;
            u16 relativeAngle;
            int xi;
            int inverseContactSin;
            int movingNormal;
            int pixelY;
            int movingVelocityX;
            int hitNormal;
            int hitVelocityX;
            int movingResultY;
            int hitResultY;
            int hitVelocityY;

            /* Contact line, from the hit stone to the moving one. */
            dx = mStone[stoneIndex].x - mStone[hitIndex].x;
            dy = mStone[stoneIndex].y - mStone[hitIndex].y;
            contactAngle = cstd::atan2(dy, dx);
            relativeAngle = -contactAngle;
            /* Both velocities as x/y. If the hit stone has zero y velocity,
             * it takes half the moving stone's y velocity before the exchange. */
            pAngle = &mStone[stoneIndex].angle;
            pSpeed = &mStone[stoneIndex].speed;
            /* The index stays by hand here: FX_SinIdx/FX_CosIdx at these eight
             * reads, with or without an index local, reallocate registers
             * across the function (57-99 words). */
            angleIndex = (mStone[stoneIndex].angle >> 4) * 2;
            movingVelocityX = FX_MUL(FX_SinCosTable_[angleIndex + 1], mStone[stoneIndex].speed);
            movingVelocityY = FX_MUL(FX_SinCosTable_[angleIndex], mStone[stoneIndex].speed);
            pHitAngle = &mStone[hitIndex].angle;
            angleIndex = (mStone[hitIndex].angle >> 4) * 2;
            hitVelocityX = FX_MUL(FX_SinCosTable_[angleIndex + 1], mStone[hitIndex].speed);
            hitVelocityY = FX_MUL(FX_SinCosTable_[angleIndex], mStone[hitIndex].speed);
            if (hitVelocityY == 0)
                hitVelocityY = movingVelocityY >> 1;
            /* sin/cos of -contactAngle rotate into the contact frame; sin/cos of
             * +contactAngle rotate back out. */
            angleIndex = (relativeAngle >> 4) * 2;
            inverseContactSin = FX_SinCosTable_[angleIndex];
            inverseContactCos = FX_SinCosTable_[angleIndex + 1];
            relativeAngle = -relativeAngle;
            angleIndex = (relativeAngle >> 4) * 2;
            contactSin = FX_SinCosTable_[angleIndex];
            contactCos = FX_SinCosTable_[angleIndex + 1];

            /* Normal and tangential components of each velocity. */
            movingNormal = FX_MUL(inverseContactCos, movingVelocityX);
            movingNormal -= FX_MUL(inverseContactSin, movingVelocityY);
            movingTangent = FX_MUL(inverseContactSin, movingVelocityX) +
                            FX_MUL(inverseContactCos, movingVelocityY);
            hitNormal =
                FX_MUL(inverseContactCos, hitVelocityX) - FX_MUL(inverseContactSin, hitVelocityY);
            hitTangent =
                FX_MUL(inverseContactSin, hitVelocityX) + FX_MUL(inverseContactCos, hitVelocityY);
            /* Swap the normal components and rotate back: dx/movingResultY for the
             * moving stone, hitResultX/hitResultY for the one it hit. */
            dx = FX_MUL(contactCos, hitNormal) - FX_MUL(contactSin, movingTangent);
            movingResultY = FX_MUL(contactSin, hitNormal) + FX_MUL(contactCos, movingTangent);
            hitResultX = FX_MUL(contactCos, movingNormal) - FX_MUL(contactSin, hitTangent);
            hitResultY = FX_MUL(contactSin, movingNormal) + FX_MUL(contactCos, hitTangent);
            *pAngle = cstd::atan2(movingResultY, dx);
            *pSpeed = cstd::sqrt(((long long)dx * dx + (long long)movingResultY * movingResultY));

            /* Separate the stones along the contact line, then keep the
             * moving one on the board and hand any overshoot to the other. */
            mStone[stoneIndex].x = mStone[hitIndex].x + FX_MUL(contactCos, FX32_CONST(27));
            mStone[stoneIndex].y = mStone[hitIndex].y + FX_MUL(contactSin, FX32_CONST(27));
            xi = mStone[stoneIndex].x >> 12;
            pixelY = mStone[stoneIndex].y >> 12;
            if (xi - CURLING_STONE_RADIUS < 0) {
                xi = mStone[stoneIndex].x - FX32_CONST(12);
                mStone[hitIndex].x += xi;
                mStone[stoneIndex].x = FX32_CONST(12);
            }
            if (xi + CURLING_STONE_RADIUS > CURLING_SHEET_W) {
                mStone[hitIndex].x += mStone[stoneIndex].x - FX32_CONST(244);
                mStone[stoneIndex].x = FX32_CONST(244);
            }
            if (pixelY - CURLING_STONE_RADIUS < -CURLING_SHEET_TOP) {
                mStone[hitIndex].y += mStone[stoneIndex].y + FX32_CONST(212);
                mStone[stoneIndex].y = -FX32_CONST(212);
            }

            *pHitAngle = cstd::atan2(hitResultY, hitResultX);
            mStone[hitIndex].speed = cstd::sqrt(
                ((long long)hitResultX * hitResultX + (long long)hitResultY * hitResultY));
            mStone[stoneIndex].state = CURLING_STONE_SLIDE;
            mStone[hitIndex].state = CURLING_STONE_SLIDE;
            if (mStone[hitIndex].speed >= FX32_CONST(3.5)) {
                mStone[hitIndex].fast = 1;
            } else {
                mStone[hitIndex].fast = 0;
            }
            PlayBank2AtScreenX(NCS_SE_MGT_CUR_KORA_CLASH, mStone[stoneIndex].x);
            return;
        }
    }
}

/* Sets stone i's spin from the x component of its velocity:
 * -(cos(angle) * speed) / 4. */
void dScMgCurling_c::SetStoneSpin(int stoneIndex) {
    int cosHeading = FX_CosIdx(mStone[stoneIndex].angle >> 4);
    int speed = mStone[stoneIndex].speed;
    mStone[stoneIndex].spin = -FX_MUL(cosHeading, speed) >> 2;
}

/* Stone i while it is being dragged. With the stylus down the stone
 * follows the touch point plus the grab offset (grabX/grabY), its x kept
 * between 0xe and 0xf2 units, and the offset is recomputed; with the stylus
 * up the drag state clears and, if the aimed stone (mAimX/mAimY) overlaps it, the
 * aimed stone is moved just below it. */
void dScMgCurling_c::Stone_Drag(int stoneIndex) {
    unsigned char playerSlot = gActivePlayerSlot;
    if (gTouchInfo[playerSlot].held) {
        int stoneXPixels, grabXPixels, grabYPixels;
        mStone[stoneIndex].x = mStone[stoneIndex].grabX + (gTouchInfo[playerSlot].x << 12);
        stoneXPixels = mStone[stoneIndex].x >> 12;
        if (stoneXPixels < CURLING_STONE_MIN_X)
            mStone[stoneIndex].x = FX32_CONST(14);
        if (stoneXPixels > CURLING_STONE_MAX_X)
            mStone[stoneIndex].x = FX32_CONST(242);
        grabXPixels = (mStone[stoneIndex].x >> 12) - gTouchInfo[gActivePlayerSlot].x;
        grabYPixels = (mStone[stoneIndex].y >> 12) - gTouchInfo[playerSlot].y;
        mStone[stoneIndex].grabX = grabXPixels << 12;
        mStone[stoneIndex].grabY = grabYPixels << 12;
    } else {
        int dx, dy;
        mStone[stoneIndex].state = CURLING_STONE_WAIT_RELEASE;
        dx = (mAimX - mStone[stoneIndex].x) >> 12;
        dy = (mAimY - mStone[stoneIndex].y) >> 12;
        if (dx < -CURLING_GRAB_HALF_W)
            return;
        if (dx > CURLING_GRAB_HALF_W)
            return;
        if (dy < -CURLING_GRAB_HALF_H)
            return;
        if (dy <= CURLING_GRAB_HALF_H)
            mAimY = mStone[stoneIndex].y + FX32_CONST(21);
    }
}

/* A tail-call veneer to ResolveStoneCollision. */
void dScMgCurling_c::Stone_Collide(int idx) {
    ResolveStoneCollision(idx);
}

/* Stone idx while it slides. Moves it by its velocity, adds the spin to
 * the angle, bounces it off the four walls (with a sound), then takes
 * friction off the speed: a base of speed/512 (at least 0x1c), more in the
 * five bands below the house from the sCurlingSlideZoneEdges tables, and a
 * steeper rate while the stone still travels upward above -0x20. At zero
 * speed the stone stops (state 2). The collision and spin helpers run, and
 * the slide sound (slideSnd) is retuned to the speed. */
void dScMgCurling_c::Stone_Slide(int stoneIndex) {
    int zi;
    int x;
    int z;
    int xi;
    int v;
    int sbv;
    int i2;
    int s;
    int p;
    int w;
    int *pd;
    int cosAngle;
    int sinAngle;

    cosAngle = FX_CosIdx(mStone[stoneIndex].angle >> 4);
    mStone[stoneIndex].x += FX_MUL(cosAngle, mStone[stoneIndex].speed);
    sinAngle = FX_SinIdx(mStone[stoneIndex].angle >> 4);
    mStone[stoneIndex].y += FX_MUL(sinAngle, mStone[stoneIndex].speed);
    mStone[stoneIndex].heading += (u16)mStone[stoneIndex].spin;

    x = mStone[stoneIndex].x;
    z = mStone[stoneIndex].y;
    xi = x >> 12;
    zi = z >> 12;

    if (xi + CURLING_STONE_RADIUS >= CURLING_SHEET_W) {
        mStone[stoneIndex].angle = DEG(180) - mStone[stoneIndex].angle;
        mStone[stoneIndex].x = FX32_CONST(244);
        PlayBank2AtScreenX(NCS_SE_MGS_KORHIT, mStone[stoneIndex].x);
    } else if (xi - CURLING_STONE_RADIUS < 0) {
        mStone[stoneIndex].angle = DEG(180) - mStone[stoneIndex].angle;
        mStone[stoneIndex].x = FX32_CONST(12);
        PlayBank2AtScreenX(NCS_SE_MGS_KORHIT, mStone[stoneIndex].x);
    }

    if (zi + CURLING_STONE_RADIUS > CURLING_SHEET_BOTTOM) {
        mStone[stoneIndex].angle = -mStone[stoneIndex].angle;
        mStone[stoneIndex].y = FX32_CONST(180);
        PlayBank2AtScreenX(NCS_SE_MGS_KORHIT, mStone[stoneIndex].x);
    } else if (zi - CURLING_STONE_RADIUS < -CURLING_SHEET_TOP) {
        mStone[stoneIndex].angle = -mStone[stoneIndex].angle;
        mStone[stoneIndex].y = -FX32_CONST(212);
        PlayBank2AtScreenX(NCS_SE_MGS_KORHIT, mStone[stoneIndex].x);
    }

    zi = mStone[stoneIndex].speed;
    v = zi >> 9;
    if (v <= CURLING_MIN_FRICTION)
        v = CURLING_MIN_FRICTION;
    for (i2 = 0, sbv = mStone[stoneIndex].y >> 12; i2 < CURLING_NUM_THROWS; i2++) {
        if (sbv <= -(sCurlingSlideZoneEdges[i2] + CURLING_SLIDE_MARGIN)) {
            s = FX_SinIdx(mStone[stoneIndex].angle >> 4);
            if (s < 0) {
                v = zi >> sCurlingSlideShiftLeft[i2];
                if (v < sCurlingSlideMinLeft[i2])
                    v = sCurlingSlideMinLeft[i2];
            } else if (s > 0) {
                v = zi >> sCurlingSlideShiftRight[i2];
                if (v < sCurlingSlideMinRight[i2])
                    v = sCurlingSlideMinRight[i2];
            }
            break;
        }
    }

    if (sbv > -CURLING_SLIDE_MARGIN) {
        s = FX_SinIdx(mStone[stoneIndex].angle >> 4);
        if (s > 0) {
            v = zi >> 3;
            if (v <= CURLING_MIN_EDGE_FRICTION)
                v = CURLING_MIN_EDGE_FRICTION;
        }
    }

    mStone[stoneIndex].speed -= v;
    pd = &mStone[stoneIndex].speed;
    if (mStone[stoneIndex].speed <= 0) {
        mStone[stoneIndex].speed = 0;
        mStone[stoneIndex].state = CURLING_STONE_COLLIDE;
    }

    ResolveStoneCollision(stoneIndex);
    SetStoneSpin(stoneIndex);

    v = *pd;
    w = -CURLING_GLIDE_PARAM_MAX - ((CURLING_GLIDE_SPEED_FULL - (v >> 8)) * -CURLING_GLIDE_PARAM_MAX) / CURLING_GLIDE_SPEED_FULL;
    p = v >> 7;
    if (p >= CURLING_MAX_VOLUME)
        p = CURLING_MAX_VOLUME;
    mStone[stoneIndex].slideSnd = Sound_KeepLoopingWithTrackParams(mStone[stoneIndex].slideSnd, NCS_SEQARC_SYSTEM, NCS_SE_MGT_CUR_KORA_GLIDE_LV, CURLING_GLIDE_TRACK, p, w,
                                                ScreenXToPan(mStone[stoneIndex].x), 0);
}

/* Releases stone idx if the aimed stone (mAimX/mAimY) overlaps it: it takes
 * the aim angle (mSwingAng, clamped to the lower half turn) and the swing
 * speed (mSwingSpeed), is flagged fast above 0x3800, and starts sliding. The aim is
 * then put away, the stones are separated, and the throw sound plays at a
 * volume that depends on the fast flag. */
void dScMgCurling_c::Stone_WaitRelease(int idx) {
    int v, w, vol;

    if (mStylusHeld != 1)
        return;

    v = (mAimX - mStone[idx].x) >> 12;
    w = (mAimY - mStone[idx].y) >> 12;
    if (v < -CURLING_GRAB_HALF_W)
        return;
    if (v > CURLING_GRAB_HALF_W)
        return;
    if (w < -CURLING_GRAB_HALF_H)
        return;
    if (w > CURLING_GRAB_HALF_H)
        return;

    mStone[idx].state = CURLING_STONE_SLIDE;
    mStone[idx].angle = mSwingAng;
    mStone[idx].speed = mSwingSpeed;

    if (mSwingAng < DEG(213.75) || mSwingAng > DEG(326.25)) {
        if (mSwingAng >= DEG(90) && mSwingAng <= DEG(213.75)) {
            mSwingAng = DEG(213.75);
        } else {
            mSwingAng = DEG(326.25);
        }
        mStone[idx].angle = mSwingAng;
    }

    if (mSwingSpeed >= FX32_CONST(3.5)) {
        mStone[idx].fast = 1;
    } else {
        mStone[idx].fast = 0;
    }

    mNextStone = 1;
    mStoneDelay = 0;
    SeparateStones(idx);

    vol = CURLING_MAX_VOLUME;
    if (mStone[idx].fast == 0)
        vol = CURLING_HALF_VOLUME;
    PlayBank2WithTrackParams(NCS_SE_MGS_KORAAT, CURLING_HIT_TRACK, vol, 0, ScreenXToPan(mStone[idx].x));
}

/* Brings out the next stone once the mStoneDelay delay has run down: it starts
 * active at (0x80000, 0x80000), the stone count mThrown goes up (with a
 * sound from the second stone on), and the aim point resets. */
void dScMgCurling_c::BringOutNextStone() {
    if (mNextStone == 0)
        return;
    if (mStoneDelay != 0) {
        mStoneDelay--;
        if ((short)mStoneDelay <= 0)
            mStoneDelay = 0;
        return;
    }
    mNextStone = 0;
    {
        int idx = mThrown;
        if (idx >= CURLING_NUM_THROWS)
            return;
        mStone[idx].active = 1;
        mStone[idx].dealt = 1;
        mStone[idx].x = FX32_CONST(128);
        mStone[idx].y = FX32_CONST(128);
        mStone[idx].timer = 0;
        mStone[idx].fast = 0;
    }
    if (mThrown != 0)
        Sound::PlayBank2_2D(NCS_SE_MGS_RESET_BAR);
    mThrown++;
    mAimX = FX32_CONST(128);
    mAimY = FX32_CONST(176);
    mStylusHeld = 0;
    mAimShown = 1;
}

/* The scene's idle state. */
void dScMgCurling_c::Scene_Idle() {}

/* The scene's end state. After the mStateDelay delay it asks the base whether
 * the game is over, moves to state 4 with the base's own end state, and
 * clears the stones' visible flags. */
void dScMgCurling_c::Scene_End() {
    int i;
    if (mStateDelay != 0) {
        mStateDelay--;
        if ((s16)mStateDelay <= 0)
            mStateDelay = 0;
        return;
    }
    if (Mg_IsNewRecord() != 0) {
        mRoundOver = 0;
        mState = CURLING_SCENE_IDLE;
        Mg_SetSharedState(MG_STATE_RESULTS);
    } else {
        mState = CURLING_SCENE_IDLE;
        Mg_SetSharedState(MG_STATE_RESULTS);
    }
    mPromptEnabled = 0;
    mAimShown = 0;
    for (i = 0; i < CURLING_NUM_THROWS; i++) {
        mStone[i].dealt = 0;
    }
}

/* The scoring state. Runs the popup countdowns, then after the mStateDelay
 * delay either starts the next stone (state 1) or, once all five have been
 * thrown, ends the round (state 3) with the popups' points summed into the
 * score. The popups are cleared either way. */
void dScMgCurling_c::Scene_Score() {
    int i;
    int sum;

    Popup_UpdateAll();

    if (mStateDelay != 0) {
        mStateDelay--;
        if ((s16)mStateDelay <= 0)
            mStateDelay = 0;
        return;
    }

    mState = CURLING_SCENE_PLAY;
    if (mThrown >= CURLING_NUM_THROWS) {
        mState = CURLING_SCENE_END;
        mStateDelay = CURLING_RESULT_DELAY;
        mRoundOver = 1;
        sum = 0;
        Sound::PlayBank2_2D(NCS_SE_MGS_TOUCH2);
        for (i = 0; i < CURLING_NUM_THROWS; i++)
            sum += mPopup[i].points;
        Mg_SubmitScore(sum);
    }

    for (i = 0; i < CURLING_NUM_THROWS; i++) {
        mPopup[i].x = 0;
        mPopup[i].y = 0;
        mPopup[i].points = 0;
        mPopup[i].countdown = 0;
        mPopup[i].shown = 0;
        mPopup[i].live = 0;
    }

    BringOutNextStone();
}

/* The playing state. After the mStateDelay delay it shows the HUD once, runs
 * the aim state (mStylusHeld) through its table, then every active stone's own
 * state through the other table, remembering the last position of each.
 * When no stone is still moving, the popups are scored and the scene moves
 * to state 2 with a 0xc0 delay. */
void dScMgCurling_c::Scene_Play() {
    if (mStateDelay != 0) {
        mStateDelay--;
        return;
    }
    if (mPromptBlinkCount == 0) {
        mPromptEnabled = 1;
        mPromptBlinkCount = 1;
        mPromptBlinkTimer = 0;
    }
    if (mSwingTimer != 0) {
        mSwingTimer--;
    }
    (this->*sCurlingAimTable[mStylusHeld])();

    {
        int count = 0;
        int i = 0;
        for (; i < CURLING_NUM_THROWS; i++) {
            if (mStone[i].active != 0) {
                mStone[i].lastX = mStone[i].x;
                mStone[i].lastY = mStone[i].y;
                if (mStone[i].timer != 0)
                    mStone[i].timer--;
                (this->*sCurlingStoneTable[mStone[i].state])(i);
                if (mStone[i].state != CURLING_STONE_COLLIDE)
                    count++;
            }
        }
        if (count != 0)
            return;
    }
    mState = CURLING_SCENE_SCORE;
    ScoreStones();
    mStateDelay = CURLING_SCORE_DELAY;
}

/* Starts a round: clears the stones, brings out the first one and enters
 * the aiming state. */
void dScMgCurling_c::Scene_StartRound() {
    ClearStones();
    mNextStone = 1;
    mStoneDelay = 0;
    BringOutNextStone();
    mState = CURLING_SCENE_PLAY;
}

/* Picks the house (mHouse): a fresh random one of three that differs from
 * the last, or the first one when the slot still holds its 0xff reset.
 * The house centre comes from sCurlingHouseSpots and its background from
 * one of three files. */
void dScMgCurling_c::PickHouse() {
    int m;
    void *file;
    if (mHouse == CURLING_NONE) {
        mHouse = 0;
    } else {
        m = CURL_RAND(CURLING_NUM_HOUSES);
        if (mHouse == m) {
            m += CURL_RAND(CURLING_NUM_HOUSES - 1) + 1;
            if (m >= CURLING_NUM_HOUSES)
                m -= CURLING_NUM_HOUSES;
        }
        mHouse = m;
    }
    mHouseX = sCurlingHouseSpots[mHouse * 2] << 12;
    mHouseY = (sCurlingHouseSpots[mHouse * 2 + 1] - CURLING_SHEET_TOP) << 12;
    if (mHouse == 0) {
        file = LoadFile(ASSET_D_2D_MG_BG_CURLING1_NSC_BIN);
    } else if (mHouse == 1) {
        file = LoadFile(ASSET_D_2D_MG_BG_CURLING1_LEFT_NSC_BIN);
    } else if (mHouse == CURLING_NUM_HOUSES - 1) {
        file = LoadFile(ASSET_D_2D_MG_BG_CURLING1_RIGHT_NSC_BIN);
    }
    GX_LoadBG2Scr(file, 0, CURLING_SCREEN_BYTES);
    Deallocate(file);
}

/* Marks the house as not chosen yet. */
void dScMgCurling_c::ResetHouse() {
    mHouse = CURLING_NONE;
}

/* Zeroes the five stones, the five score popups and the aim fields, and
 * resets the score. */
void dScMgCurling_c::ClearStones() {
    int i;
    for (i = 0; i < CURLING_NUM_THROWS; i++) {
        mStone[i].x = 0;
        mStone[i].y = 0;
        mStone[i].speed = 0;
        mStone[i].lastX = 0;
        mStone[i].lastY = 0;
        mStone[i].slideSnd = 0;
        mStone[i].spin = 0;
        mStone[i].heading = 0;
        mStone[i].angle = 0;
        mStone[i].state = CURLING_STONE_WAIT_RELEASE;
        mStone[i].active = 0;
        mStone[i].dealt = 0;
    }
    for (i = 0; i < CURLING_NUM_THROWS; i++) {
        mPopup[i].x = 0;
        mPopup[i].y = 0;
        mPopup[i].points = 0;
        mPopup[i].countdown = 0;
        mPopup[i].live = 0;
        mPopup[i].shown = 0;
    }
    mStoneDelay = 0;
    mThrown = 0;
    mAimX = 0;
    mAimY = 0;
    mGrabX = 0;
    mGrabY = 0;
    mSwingSpeed = 0;
    mSwingAng = 0;
    mStylusHeld = 0;
    mAimShown = 0;
    mNextStone = 0;
    mRoundOver = 0;
    mStateDelay = 0;
    mUnusedThrowWord = 0;
    mSwingTimer = 0;
    Mg_SubmitScore(0);
}

/* Slot 18, one of dScMgBase_c's own undeclared slots; the inherited label
 * is the tree-wide mislabel and this is not a destructor. Restarts the
 * scene: state 0, the stones cleared, a house picked, the blend set up
 * again and the base's handle refreshed. */
void dScMgCurling_c::StartRound(int /* arg */) {
    mState = CURLING_SCENE_START_ROUND;
    ClearStones();
    PickHouse();
    G2_SetBlendAlpha(0, CURLING_BLEND_PLANE2_MAIN, CURLING_BLEND_EV1, CURLING_BLEND_EV2);
    G2S_SetBlendAlpha(0, CURLING_BLEND_PLANE2_SUB, CURLING_BLEND_EV1, CURLING_BLEND_EV2);
    mTopRecord = Mg_GetTopRecord();
}

/* Slot 9. The base's frame, then the popups, the stones, the aim sprite
 * and the falling bits. */
s32 dScMgCurling_c::Render() {
    Mg_DrawTopLeftCounter(Mg_GetTopRecord());
    Popup_DrawAll();
    DrawStonesLeft();
    DrawAimMarker();
    Bit_DrawAll();
    return 1;
}

/* Slot 6. The scene state through its table, then the falling bits. */
s32 dScMgCurling_c::Behavior() {
    int j = mState;
    (this->*sCurlingSceneTable[j])();
    Bit_UpdateAll();
    return 1;
}

/* Slot 0. Loads the board and the stone graphics for both screens, the
 * palettes and the house, then starts the first round with a 0x40 delay. */
s32 dScMgCurling_c::InitResources() {
    void *a = Ov004_LoadFileByPath(&sCurlingMgDirPath);
    void *b = Ov004_LoadFileByPath(&sCurlingBgCurling2NcgPath);
    void *f;

    if (a == 0 || b == 0)
        return 0;

    gMainScreenLayers |= DISPLAY_LAYER_BG2;
    G2_SetBG2Priority(CURLING_BG2_PRIORITY);
    G2_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9000,
                         GX_BG_CHARBASE_0x20000);
    DecompressLZ16(a, G2_GetBG2CharPtr());

    f = LoadFile(ASSET_D_2D_MG_BG_CURLING1_NCL_BIN);
    GX_LoadBGPltt(f, CURLING_BG_PLTT_OFFSET, CURLING_BG_PLTT_BYTES);
    Deallocate(f);

    f = LoadFile(ASSET_D_2D_MG_BG_CURLING1_NSC_BIN);
    GX_LoadBG2Scr(f, 0, CURLING_SCREEN_BYTES);
    Deallocate(f);

    {
        void *c7 = LoadFile(ASSET_D_2D_MG_CURLING_NCG_BIN);
        void *c8 = LoadFile(ASSET_D_2D_MG_CURLING_NCL_BIN);
        DecompressLZ16(c7, G2_GetOBJCharPtr());
        GX_LoadOBJPltt(c8, 0, CURLING_OBJ_PLTT_BYTES);

        gSubScreenLayers |= DISPLAY_LAYER_BG2;
        G2S_SetBG2Priority(CURLING_BG2_PRIORITY);
        G2S_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x4000,
                              GX_BG_CHARBASE_0x14000);
        DecompressLZ16(b, G2S_GetBG2CharPtr());

        f = LoadFile(ASSET_D_2D_MG_BG_CURLING2_NCL_BIN);
        GXS_LoadBGPltt(f, CURLING_BG_PLTT_OFFSET, CURLING_BG_PLTT_BYTES);
        Deallocate(f);

        f = LoadFile(ASSET_D_2D_MG_BG_CURLING2_NSC_BIN);
        GXS_LoadBG2Scr(f, 0, CURLING_SCREEN_BYTES);
        Deallocate(f);

        Ov004_Deallocate(a);
        Ov004_Deallocate(b);

        DecompressLZ16(c7, G2S_GetOBJCharPtr());
        GXS_LoadOBJPltt(c8, 0, CURLING_OBJ_PLTT_BYTES);
        Deallocate(c7);
        Deallocate(c8);
    }

    ClearStones();
    ResetHouse();
    PickHouse();
    mNextStone = 1;
    mStoneDelay = 0;
    BringOutNextStone();
    Bit_InitAll();
    mState = CURLING_SCENE_PLAY;
    Mg_SetTopScreenYOffset(CURLING_TOP_SCREEN_Y_OFFSET);
    mStateDelay = CURLING_STATE_DELAY;
    mRunDuringFade = 1;
    G2_SetBlendAlpha(0, CURLING_BLEND_PLANE2_MAIN, CURLING_BLEND_EV1, CURLING_BLEND_EV2);
    G2S_SetBlendAlpha(0, CURLING_BLEND_PLANE2_SUB, CURLING_BLEND_EV1, CURLING_BLEND_EV2);
    mTopRecord = Mg_GetTopRecord();
    return 1;
}

void *dScMgCurling_c_classInit() {
    return new dScMgCurling_c;
}

BaseSpawnInfo<void> g_profile_MG_CURLING = {dScMgCurling_c_classInit, 374, 374};

/* The seven state tables, in retail copy order: the five scene states, the
 * four stone states, the two stylus states, the three kind states, the four
 * kind-B drift states, the four kind-A drift states, then the three fall
 * states. Each &dScMgCurling_c::X is its own {function, adjustment} constant
 * in .data, which the static initializer copies in. */
PMF0 sCurlingSceneTable[5] = {
    &dScMgCurling_c::Scene_StartRound, &dScMgCurling_c::Scene_Play, &dScMgCurling_c::Scene_Score,
    &dScMgCurling_c::Scene_End,        &dScMgCurling_c::Scene_Idle,
};
PMF sCurlingStoneTable[4] = {
    &dScMgCurling_c::Stone_WaitRelease,
    &dScMgCurling_c::Stone_Slide,
    &dScMgCurling_c::Stone_Collide,
    &dScMgCurling_c::Stone_Drag,
};
PMF0 sCurlingAimTable[2] = {
    &dScMgCurling_c::Aim_WaitTouch,
    &dScMgCurling_c::Aim_Swing,
};
PMF sCurlingBitKindTable[3] = {
    &dScMgCurling_c::Bit_PickKind,
    &dScMgCurling_c::Bit_RunKindB,
    &dScMgCurling_c::Bit_RunKindA,
};
PMF sCurlingBitBStateTable[4] = {
    &dScMgCurling_c::BitB_StatePause,
    &dScMgCurling_c::BitB_StateDriftRight,
    &dScMgCurling_c::BitB_StateDriftLeft,
    &dScMgCurling_c::BitB_StateDriftStop,
};
PMF sCurlingBitAStateTable[4] = {
    &dScMgCurling_c::BitA_StatePause,
    &dScMgCurling_c::BitA_StateDriftRight,
    &dScMgCurling_c::BitA_StateDriftLeft,
    &dScMgCurling_c::BitA_StateDriftStop,
};
PMF sCurlingBitStateTable[3] = {
    &dScMgCurling_c::Bit_StateFallStart,
    &dScMgCurling_c::Bit_StateFallSpeedUp,
    &dScMgCurling_c::Bit_StateFallSlowDown,
};
