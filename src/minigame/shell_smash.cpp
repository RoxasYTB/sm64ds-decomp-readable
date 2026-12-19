enum dScMgCurling2_c_AssetId {
    ASSET_D_2D_MG_BG_JOKYU_CURLING1_MATO_NSC_BIN = 0x0041,
    ASSET_D_2D_MG_BG_JOKYU_CURLING1_NSC_BIN = 0x0042,
    ASSET_D_2D_MG_BG_JOKYU_CURLING2_NSC_BIN = 0x0043,
    ASSET_D_2D_MG_BG_JOKYU_CURLING_NCL_BIN = 0x0045,
    ASSET_D_2D_MG_CURLING_NCG_BIN = 0x00c7,
    ASSET_D_2D_MG_CURLING_NCL_BIN = 0x00c8
};

#define CURLING2_PIECE_Y_INDEX_DOWN   2
#define CURLING2_PIECE_Y_TARGET_RANGE 16
#define CURLING2_PIECE_HOLD_RANGE     0x40
#define CURLING2_PIECE_HOLD_MIN       0x60
#define CURLING2_PIECE_FAST_HOLD_RANGE 0x30
#define CURLING2_PIECE_FAST_HOLD_MIN  0x30
#define CURLING2_SWING_SPEED_GAIN     9
#define CURLING2_SHADOW_PRIORITY      2
#define CURLING2_GLIDE_PARAM_MAX      0xfa
#define CURLING2_GLIDE_SPEED_FULL     0xc0
#define CURLING2_GLIDE_TRACK          7
#define CURLING2_PIECE_RESEED_BASE    32
#define CURLING2_PIECE_RESEED_SPREAD  32
#define CURLING2_PIECE_Y_REST         0x100
#define CURLING2_PIECE_Y_STEP         0x10
#define CURLING2_PIECE_Y_TARGET_BASE  0x300
#define CURLING2_PIECE_X_SLOW_LIMIT   0x300
#define CURLING2_PIECE_X_SLOW_STEP    8
#define CURLING2_PIECE_X_FAST_LIMIT   0x400
#define CURLING2_PIECE_X_FAST_STEP    0x20
#define CURLING2_PIECE_X_SLOTS        32
#define CURLING2_PIECE_WRAP_Y         0xc8
#define CURLING2_VALUE_SCORE_STEP     10
#define CURLING2_VALUE_SCORE_PLAIN    100

#pragma defer_codegen off

#include "base_types.h"
#include "nitro/hw/io_registers.h"
#include "minigame/shell_smash.h"
#include "engine/render/sprite_attributes.h"
#include "game/actor/spawn_params.h"
#include "game/player/player_controls.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "nitro/gx/gx_2d.h"
#include "engine/math/course_random.h"
#include "engine/math/calc.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/gx/gx_vram_load.h"
#include "nitro/mi/mi_memory_ops.h"
#include "audio/sound_ids.h"

#define CURLING2_NUM_THROWS      5
#define CURLING2_NUM_SEED_STONES 6
#define CURLING2_NONE            0xff
#define CURLING2_MAX_COMBO       0x17
#define CURLING2_VALUE_FRAMES    0x40
#define CURLING2_STATE_DELAY     64
#define CURLING2_MAX_VOLUME      0x7f
#define CURLING2_HALF_VOLUME     0x3f
#define CURLING2_VALUE_TARGET_COLOR 0x32
#define CURLING2_VALUE_GRAVITY   0x40
#define CURLING2_X_STILL         3
#define CURLING2_NUM_STEP_PICKS  2
#define CURLING2_PIECE_COUNTDOWN_RANGE 16
#define CURLING2_PIECE_NUM_SPRITES 5
#define CURLING2_NUM_MARKS       5
#define CURLING2_CURSOR_ORIGIN_X 32
#define CURLING2_CURSOR_ORIGIN_Y 8
#define CURLING2_SWING_REVERSE_PX 10
#define CURLING2_MAX_SWING_SPEED 0xc000
#define CURLING2_HIT_SOUND_COOLDOWN 6
#define CURLING2_SHADOW_DY       8
#define CURLING2_STONE_MIN_X     0xe
#define CURLING2_STONE_MAX_X     0xf2
#define CURLING2_MIN_FRICTION    0x1c
#define CURLING2_HIT_TRACK       5
#define CURLING2_SEED_Y_OFFSET   0x20
#define CURLING2_NUM_SCROLL_SETS 4
#define CURLING2_BG_PRIORITY     2

#define CURLING2_STONE_DIAMETER   0x18
#define CURLING2_STONE_SEPARATION 0x1a
#define CURLING2_STONE_RADIUS     0xc
#define CURLING2_SHEET_W          0x100
#define CURLING2_SHEET_TOP        0xe0
#define CURLING2_SHEET_BOTTOM     0xc0
#define CURLING2_GRAB_HALF_W      0x2e
#define CURLING2_GRAB_HALF_H      0x14

#define CURLING2_BG_CENTER        0x80
#define CURLING2_LEFT_STONE_X     0xd0
#define CURLING2_LEFT_LABEL_X     0xe8
#define CURLING2_LEFT_COUNT_X     0xf8
#define CURLING2_LEFT_STONE_Y     0xb4

#define CURLING2_BLEND_PLANE2_MAIN 0xd
#define CURLING2_BLEND_PLANE2_SUB  4
#define CURLING2_BLEND_EV1         2
#define CURLING2_BLEND_EV2         0x10
#define CURLING2_BG_PLTT_OFFSET    0x60
#define CURLING2_BG_PLTT_BYTES     0x1a0
#define CURLING2_SCREEN_BYTES      0x800
#define CURLING2_FILL_BYTES        0x1000
#define CURLING2_BG_FILL           0x4300
#define CURLING2_OBJ_PLTT_BYTES    0x100
#define CURLING2_TOP_SCREEN_Y_OFFSET 0x20

#define CURLING2_SWING_READY    0
#define CURLING2_SWING_REVERSED 1
#define CURLING2_SWING_STROKE   2

#define CURLING2_VALUE_OFF    0
#define CURLING2_VALUE_TARGET 1
#define CURLING2_VALUE_PLAIN  2
#define CURLING2_VALUE_COUNT  60
#define CURLING2_PIECE_COUNT  50

#define CURLING2_DRAG_BEGIN  0
#define CURLING2_DRAG_UPDATE 1

#define CURLING2_STONE_WAIT  0
#define CURLING2_STONE_SLIDE 1
#define CURLING2_STONE_REST  2
#define CURLING2_STONE_STEER 3

#define CURLING2_BEGIN_ROUND 0
#define CURLING2_PLAY        1
#define CURLING2_NEXT_THROW  2
#define CURLING2_END_ROUND   3
#define CURLING2_IDLE        4

typedef void (dScMgCurling2_c::*PMF)(int);
typedef void (dScMgCurling2_c::*PMF0)();
typedef void (dScMgCurling2_c::*PMF1)(int);

extern "C" {
extern int Mg_GetSubmittedScore(void);
extern void Mg_SubmitScore(int self);
extern int Mg_IsNewRecord(void);
extern int Mg_GetTopRecord(void);
extern void *Ov004_LoadFileByPath(const char *p);
extern void Mg_RenderSubSpriteMtx(OamAttr *a, int b, int c, Matrix2x2 *matrix);
extern void Mg_SetTopScreenYOffset(int a);
extern void Mg_SetSharedState(s32 state);
extern void Mg_DrawTopLeftCounter(int self);
extern void Mg_DrawTopRightCounter(int a, int b);
extern void Mg_DrawNumber(int a, int b, int c, int d, int e, int f, int g);
extern void Mg_DrawBigNumber(int a, int b, int c, int d, int e, int f, int g);
extern void Mg_RenderSpriteBoth(OamAttr *a, int b, int c, int d, int e);
extern void PlayBank2AtScreenX(int id, int v);
struct OamAttr;
struct Matrix2x2;
extern void DrawOamSprite(OamAttr *attr, int x, int y, Matrix2x2 *mtx);
extern void RenderOamBothScreens(void *a0, int a1, int a2, int a3, int a4, Matrix2x2 *a5);
extern int GetGameLanguage(void);
extern void SetBg2Offset(int a, int b);
extern void SetBg0Offset(int a, int b);
extern void DecompressLZ16(const void *src, void *dst);
extern void *LoadFile(int handle);
extern void Deallocate(void *p);
extern void Ov004_Deallocate(void *p);

extern void GX_LoadBG3Scr(void *a, u32 b, u32 c);

extern u8 gMainScreenLayers;
extern u8 gSubScreenLayers;
extern const unsigned char sCurling2StepXPicks[2] = {1, 2};
extern const unsigned char sCurling2StepXFastPicks[2] = {1, 2};
extern const int sCurling2StepModes[2] = {1, 2};
extern const int sCurling2SeedStoneX[6] = {98, 128, 158, 113, 143, 128};
extern const int sCurling2SeedStoneY[6] = {124, 124, 124, 96, 96, 68};
extern const int sCurling2ScrollX[8] = {128, 128, 128, 0, 0, 256, 128, 256};
extern const int sCurling2ScrollY[8] = {96, 96, 0, 96, 56, 56, 0, 96};
extern OamAttr *sCurlingBitSprites[];
extern OamAttr **sCurling2CounterSprites[];
extern OamAttr sCurling2CursorSprites[];
extern char sCurling2BgJokyuNcgPath;

extern PMF0 sCurling2DragTable[];
extern PMF sCurling2StepModeTable[];
extern PMF sCurling2StepYTable[];
extern PMF sCurling2StepXFastTable[];
extern PMF1 sCurling2StoneTable[];
extern PMF sCurling2StepXTable[];
extern PMF0 sCurling2BehaviorTable[];
}

OamAttr sCurling2StoneSprite = {0x00f0, 0x81f0, 0x2000, 0x0000};
OamAttr sCurling2TargetStoneSprite = {0x00f0, 0x81f0, 0x4000, 0x0000};
OamAttr sCurling2StonesSprites = {0x04f0, 0x81f0, 0x3404, 0x0000};
extern int ScreenXToPan(int a);
extern int Sound_KeepLoopingWithTrackParams(int a, int b, int c, int d, int e, int f, int g, s16 h);
extern void PlayBank2WithTrackParams(int a0, int a1, int a2, int a3, int s0);

namespace cstd {
s16 atan2(s32, s32);
s32 sqrt(u64 value);
}
namespace Sound {
void PlayBank2_2D(unsigned int id);
}

dScMgCurling2_c::~dScMgCurling2_c() {}

void dScMgCurling2_c::DrawValues() {
    int i;
    for (i = 0; i < CURLING2_VALUE_COUNT; i++) {
        unsigned char mode = mValue[i].mode;
        if (mode != CURLING2_VALUE_OFF) {
            int x = mValue[i].x >> 0xc;
            int y = mValue[i].y >> 0xc;
            int value = mValue[i].value;
            if (mode == CURLING2_VALUE_TARGET) {
                Mg_DrawNumber(x, y, value, -1, -1, 0, 0);
            } else {
                Mg_DrawNumber(x, y, value, -1, -1, 0, CURLING2_VALUE_TARGET_COLOR);
            }
        }
    }
}

void dScMgCurling2_c::AgeValues() {
    int i;
    for (i = 0; i < CURLING2_VALUE_COUNT; i++) {
        if (mValue[i].live != 0) {
            if (mValue[i].lifetime != 0) {
                mValue[i].lifetime -= 1;
                mValue[i].y += mValue[i].yInc;
                mValue[i].yInc -= CURLING2_VALUE_GRAVITY;
            } else {
                mValue[i].live = 0;
                mValue[i].mode = CURLING2_VALUE_OFF;
            }
        }
    }
}

void dScMgCurling2_c::SpawnValue(int stone, int other) {
    int i;
    int sx;
    int sy;

    for (i = 0; i < CURLING2_VALUE_COUNT; i++) {
        if (mValue[i].live != 0)
            continue;

        sx = mStone[stone].x + mStone[other].x;
        sy = mStone[stone].y + mStone[other].y;

        mValue[i].live = 1;
        mValue[i].mode = CURLING2_VALUE_TARGET;
        mValue[i].x = sx >> 1;
        mValue[i].y = sy >> 1;
        mValue[i].lifetime = CURLING2_VALUE_FRAMES;
        mValue[i].xInc = 0;
        mValue[i].yInc = 0;

        if (mStone[stone].target != 0 && mStone[other].target != 0) {
            mValue[i].value = (combo + 1) * CURLING2_VALUE_SCORE_STEP;
        } else if (mStone[stone].target != 0 || mStone[other].target != 0) {
            mValue[i].value = (combo + 1) * CURLING2_VALUE_SCORE_STEP;
        } else {
            mValue[i].value = (combo + 1) * CURLING2_VALUE_SCORE_PLAIN;
            mValue[i].mode = CURLING2_VALUE_PLAIN;
        }

        combo++;
        if (combo >= CURLING2_MAX_COMBO)
            combo = CURLING2_MAX_COMBO;
        Mg_SubmitScore(mValue[i].value + Mg_GetSubmittedScore());
        return;
    }
}

void dScMgCurling2_c::ClearValues() {
    int i;
    for (i = 0; i < CURLING2_VALUE_COUNT; i++) {
        mValue[i].live = 0;
        mValue[i].mode = CURLING2_VALUE_OFF;
    }
}

void dScMgCurling2_c::DrawPieces() {
    int i;
    for (i = 0; i < CURLING2_PIECE_COUNT; i++) {
        if (mPiece[i].drawEnable) {
            int x = mPiece[i].x >> 0xc;
            int y = mPiece[i].y >> 0xc;
            Mg_RenderSubSpriteMtx(sCurlingBitSprites[mPiece[i].sprite0], x, y, 0);
            DrawOamSprite(sCurlingBitSprites[mPiece[i].sprite1], x, y, 0);
        }
    }
}

void dScMgCurling2_c::StepYRampDown(int entry) {
    if (mPiece[entry].countdown3 != 0) {
        mPiece[entry].countdown3--;
        if ((s16)mPiece[entry].countdown3 < 0)
            mPiece[entry].countdown3 = 0;
    } else if (mPiece[entry].yInc > CURLING2_PIECE_Y_REST) {
        mPiece[entry].yInc -= CURLING2_PIECE_Y_STEP;
        if ((short)mPiece[entry].yInc < CURLING2_PIECE_Y_REST)
            mPiece[entry].yInc = CURLING2_PIECE_Y_REST;
    } else {
        mPiece[entry].yIndex = 0;
    }
}

void dScMgCurling2_c::StepYRampUp(int entry) {
    if (mPiece[entry].yTarget > mPiece[entry].yInc) {
        mPiece[entry].yInc += CURLING2_PIECE_Y_STEP;
        if (mPiece[entry].yTarget > mPiece[entry].yInc)
            mPiece[entry].yInc = mPiece[entry].yTarget;
    }
    if (mPiece[entry].countdown3 != 0) {
        mPiece[entry].countdown3--;
        if ((s16)mPiece[entry].countdown3 < 0)
            mPiece[entry].countdown3 = 0;
    } else {
        mPiece[entry].yIndex = CURLING2_PIECE_Y_INDEX_DOWN;
        mPiece[entry].countdown3 = (u8)(MG_RAND(CURLING2_PIECE_RESEED_SPREAD) + CURLING2_PIECE_RESEED_BASE);
    }
}

void dScMgCurling2_c::StepYRestart(int entry) {
    mPiece[entry].yInc = 0;
    mPiece[entry].yTarget = (MG_RAND(CURLING2_PIECE_Y_TARGET_RANGE) << 4) + CURLING2_PIECE_Y_TARGET_BASE;
    mPiece[entry].yIndex = 1;
    mPiece[entry].countdown3 = (u8)(MG_RAND(CURLING2_PIECE_RESEED_SPREAD) + CURLING2_PIECE_RESEED_BASE);
}

void dScMgCurling2_c::StepXSettle(int entry) {
    mPiece[entry].x = mPiece[entry].x + mPiece[entry].xInc;
    mPiece[entry].y = mPiece[entry].y + mPiece[entry].yInc;
    if (mPiece[entry].countdown != 0) {
        mPiece[entry].countdown2--;
        if ((s16)mPiece[entry].countdown2 < 0)
            mPiece[entry].countdown2 = 0;
        return;
    }
    if (mPiece[entry].xInc > 0) {
        mPiece[entry].xInc = mPiece[entry].xInc - CURLING2_PIECE_X_SLOW_STEP;
        if ((s16)mPiece[entry].xInc < 0)
            mPiece[entry].xInc = 0;
        return;
    }
    if (mPiece[entry].xInc < 0) {
        mPiece[entry].xInc = mPiece[entry].xInc + CURLING2_PIECE_X_SLOW_STEP;
        if (mPiece[entry].xInc > 0)
            mPiece[entry].xInc = 0;
        return;
    }
    mPiece[entry].xIndex = 0;
}

void dScMgCurling2_c::StepXPushNeg(int entry) {
    mPiece[entry].x = mPiece[entry].x + mPiece[entry].xInc;
    mPiece[entry].y = mPiece[entry].y + mPiece[entry].yInc;

    if (mPiece[entry].countdown != 0) {
        mPiece[entry].countdown--;
        if ((s16)mPiece[entry].countdown < 0)
            mPiece[entry].countdown = 0;
        return;
    }

    if (mPiece[entry].xInc > -CURLING2_PIECE_X_SLOW_LIMIT) {
        mPiece[entry].xInc -= CURLING2_PIECE_X_SLOW_STEP;
        if (mPiece[entry].xInc <= -CURLING2_PIECE_X_SLOW_LIMIT)
            mPiece[entry].xInc = CURLING2_PIECE_X_SLOW_LIMIT;
    }

    if (mPiece[entry].countdown2 != 0) {
        mPiece[entry].countdown2--;
        if ((s16)mPiece[entry].countdown2 < 0)
            mPiece[entry].countdown2 = 0;
        return;
    }

    mPiece[entry].xIndex = CURLING2_X_STILL;
    mPiece[entry].countdown2 = (u8)(MG_RAND(CURLING2_PIECE_RESEED_SPREAD) + CURLING2_PIECE_RESEED_BASE);
}

void dScMgCurling2_c::StepXPushPos(int entry) {
    mPiece[entry].x += mPiece[entry].xInc;
    mPiece[entry].y += mPiece[entry].yInc;

    if (mPiece[entry].countdown != 0) {
        mPiece[entry].countdown--;
        if ((s16)mPiece[entry].countdown < 0)
            mPiece[entry].countdown = 0;
        return;
    }

    if (mPiece[entry].xInc < CURLING2_PIECE_X_SLOW_LIMIT) {
        mPiece[entry].xInc += CURLING2_PIECE_X_SLOW_STEP;
        if (mPiece[entry].xInc >= CURLING2_PIECE_X_SLOW_LIMIT)
            mPiece[entry].xInc = CURLING2_PIECE_X_SLOW_LIMIT;
    }

    if (mPiece[entry].countdown2 != 0) {
        mPiece[entry].countdown2--;
        if ((s16)mPiece[entry].countdown2 < 0)
            mPiece[entry].countdown2 = 0;
        return;
    }

    mPiece[entry].xIndex = CURLING2_X_STILL;
    mPiece[entry].countdown2 = (u8)(MG_RAND(CURLING2_PIECE_RESEED_SPREAD) + CURLING2_PIECE_RESEED_BASE);
}

void dScMgCurling2_c::StepXPick(int entry) {
    if (mPiece[entry].countdown != 0) {
        mPiece[entry].countdown--;
        if ((s16)mPiece[entry].countdown < 0)
            mPiece[entry].countdown = 0;
        return;
    }
    mPiece[entry].xInc = 0;
    mPiece[entry].xIndex = sCurling2StepXPicks[MG_RAND(CURLING2_NUM_STEP_PICKS)];
    mPiece[entry].countdown = (u8)MG_RAND(CURLING2_PIECE_COUNTDOWN_RANGE);
    mPiece[entry].countdown2 = (u8)(MG_RAND(CURLING2_PIECE_HOLD_RANGE) + CURLING2_PIECE_HOLD_MIN);
}

void dScMgCurling2_c::StepXAndY(int entry) {
    unsigned char k0 = mPiece[entry].xIndex;
    (this->*sCurling2StepXTable[k0])(entry);
    unsigned char k1 = mPiece[entry].yIndex;
    (this->*sCurling2StepYTable[k1])(entry);
}

void dScMgCurling2_c::StepXSettleFast(int entry) {
    mPiece[entry].x += mPiece[entry].xInc;
    mPiece[entry].y += mPiece[entry].yInc;
    if (mPiece[entry].xInc > 0) {
        mPiece[entry].xInc -= CURLING2_PIECE_X_FAST_STEP;
        if ((short)mPiece[entry].xInc < 0)
            mPiece[entry].xInc = 0;
    } else if (mPiece[entry].xInc < 0) {
        mPiece[entry].xInc += CURLING2_PIECE_X_FAST_STEP;
        if (mPiece[entry].xInc > 0)
            mPiece[entry].xInc = 0;
    } else {
        mPiece[entry].xIndex = 0;
    }
}

void dScMgCurling2_c::StepXPushNegFast(int entry) {
    mPiece[entry].x = mPiece[entry].x + mPiece[entry].xInc;
    mPiece[entry].y = mPiece[entry].y + mPiece[entry].yInc;

    if (mPiece[entry].countdown != 0) {
        mPiece[entry].countdown--;
        if ((s16)mPiece[entry].countdown < 0)
            mPiece[entry].countdown = 0;
        return;
    }

    if (mPiece[entry].xInc > -CURLING2_PIECE_X_FAST_LIMIT) {
        mPiece[entry].xInc -= CURLING2_PIECE_X_FAST_STEP;
        if (mPiece[entry].xInc <= -CURLING2_PIECE_X_FAST_LIMIT)
            mPiece[entry].xInc = CURLING2_PIECE_X_FAST_LIMIT;
    }

    if (mPiece[entry].countdown2 != 0) {
        mPiece[entry].countdown2--;
        if ((s16)mPiece[entry].countdown2 < 0)
            mPiece[entry].countdown2 = 0;
        return;
    }

    mPiece[entry].xIndex = CURLING2_X_STILL;
}

void dScMgCurling2_c::StepXPushPosFast(int entry) {
    mPiece[entry].x += mPiece[entry].xInc;
    mPiece[entry].y += mPiece[entry].yInc;

    if (mPiece[entry].countdown != 0) {
        mPiece[entry].countdown--;
        if ((s16)mPiece[entry].countdown < 0)
            mPiece[entry].countdown = 0;
        return;
    }

    if (mPiece[entry].xInc < CURLING2_PIECE_X_FAST_LIMIT) {
        mPiece[entry].xInc += CURLING2_PIECE_X_FAST_STEP;
        if (mPiece[entry].xInc >= CURLING2_PIECE_X_FAST_LIMIT)
            mPiece[entry].xInc = CURLING2_PIECE_X_FAST_LIMIT;
    }

    if (mPiece[entry].countdown2 != 0) {
        mPiece[entry].countdown2--;
        if ((s16)mPiece[entry].countdown2 < 0)
            mPiece[entry].countdown2 = 0;
        return;
    }

    mPiece[entry].xIndex = CURLING2_X_STILL;
}

void dScMgCurling2_c::StepXPickFast(int entry) {
    if (mPiece[entry].countdown != 0) {
        mPiece[entry].countdown--;
        if ((s16)mPiece[entry].countdown < 0)
            mPiece[entry].countdown = 0;
        return;
    }
    mPiece[entry].xInc = 0;
    mPiece[entry].yInc = (MG_RAND(32) << 4) + 0x600;
    mPiece[entry].xIndex = sCurling2StepXFastPicks[MG_RAND(CURLING2_NUM_STEP_PICKS)];
    mPiece[entry].countdown = (u8)MG_RAND(CURLING2_PIECE_COUNTDOWN_RANGE);
    mPiece[entry].countdown2 = (u8)(MG_RAND(CURLING2_PIECE_FAST_HOLD_RANGE) + CURLING2_PIECE_FAST_HOLD_MIN);
}

void dScMgCurling2_c::StepXOnly(int entry) {
    unsigned char idx = mPiece[entry].xIndex;
    (this->*sCurling2StepXFastTable[idx])(entry);
}

void dScMgCurling2_c::PickStepMode(int entry) {
    unsigned roll = MG_RAND(8);
    int pick = 0;
    if (roll == 5)
        pick = 1;
    mPiece[entry].modeIndex = sCurling2StepModes[pick];
    mPiece[entry].xIndex = 0;
}

void dScMgCurling2_c::StepPieces() {
    int i;
    for (i = 0; i < CURLING2_PIECE_COUNT; i++) {
        if (mPiece[i].updateEnable != 0) {
            unsigned char idx = mPiece[i].modeIndex;
            (this->*sCurling2StepModeTable[idx])(i);
            if ((mPiece[i].y >> 0xc) >= CURLING2_PIECE_WRAP_Y) {
                mPiece[i].x = MG_RAND(CURLING2_PIECE_X_SLOTS) << 15;
                mPiece[i].y = -FX32_CONST(8);
                mPiece[i].xIndex = 0;
                mPiece[i].modeIndex = 0;
                mPiece[i].yIndex = 0;
            }
        }
    }
}

void dScMgCurling2_c::SeedPieces() {
    int i;
    unsigned int v;

    i = 0;
    for (; i < CURLING2_PIECE_COUNT; i++) {
        mPiece[i].x = 0;
        mPiece[i].y = 0;
        mPiece[i].xInc = 0;
        mPiece[i].yInc = 0;
        mPiece[i].countdown = 0;
        mPiece[i].countdown2 = 0;
        mPiece[i].countdown3 = 0;
        mPiece[i].updateEnable = 0;
        mPiece[i].modeIndex = 0;
        mPiece[i].xIndex = 0;
        mPiece[i].yIndex = 0;
        mPiece[i].drawEnable = 0;
        mPiece[i].sprite0 = 0;
        mPiece[i].sprite1 = 1;
    }

    i = 0;
    for (; i < CURLING2_PIECE_COUNT; i++) {
        mPiece[i].x = MG_RAND(CURLING2_PIECE_X_SLOTS) << 15;
        mPiece[i].y = -FX32_CONST(8);
        mPiece[i].updateEnable = 1;
        mPiece[i].drawEnable = 1;
        mPiece[i].modeIndex = 0;
        mPiece[i].xIndex = 0;

        mPiece[i].sprite0 = MG_RAND(CURLING2_PIECE_NUM_SPRITES);

        v = mPiece[i].sprite0 + MG_RAND(CURLING2_PIECE_NUM_SPRITES - 1) + 1;
        v = v & 0xff;
        if (v >= CURLING2_PIECE_NUM_SPRITES)
            v = (v - CURLING2_PIECE_NUM_SPRITES) & 0xff;
        mPiece[i].sprite1 = v;

        mPiece[i].countdown = (((i & 7) << 6) + MG_RAND(0x30));

        mPiece[i].x = MG_RAND(CURLING2_PIECE_X_SLOTS) << 15;

        mPiece[i].y = ((MG_RAND(0x1a) << 3) - 8) << 0xc;
        mPiece[i].countdown = 0;
    }
}

void dScMgCurling2_c::DrawMarks() {
    int i;

    Mg_DrawTopRightCounter(Mg_GetSubmittedScore(), 6 );
    for (i = 0; i < CURLING2_NUM_MARKS; i++) {
        if (mMark[i].drawn)
            Mg_DrawBigNumber(mMark[i].x >> 12, mMark[i].y >> 12, mMark[i].value, -1, -1, 0, 0);
    }
}

void dScMgCurling2_c::AgeMarks() {
    int i;

    for (i = 0; i < CURLING2_NUM_MARKS; i++) {
        if (mMark[i].enable == 0)
            continue;
        if (mMark[i].countdown == 0)
            continue;
        mMark[i].countdown--;
        if (mMark[i].countdown != 0)
            continue;
        mMark[i].drawn = 1;
        Sound::PlayBank2_2D(NCS_SE_MGS_TOUCH2);
    }
}

void dScMgCurling2_c::DrawCursor() {
    if (mCursorVisible == 0)
        return;

    int x = mDragX;
    int y = mDragY;
    Mg_RenderSpriteBoth(sCurling2CursorSprites, (x >> 12) - CURLING2_CURSOR_ORIGIN_X, (y >> 12) - CURLING2_CURSOR_ORIGIN_Y, -1, 0);
}

void dScMgCurling2_c::DragUpdate() {
    u8 idx;
    int dx;
    int oldx;
    int oldy;
    int diff;
    u16 oldAng;
    int mag;

    idx = gActivePlayerSlot;
    if (gTouchInfo[idx].held != 0) {
        int dy2;
        int dy;
        u8 bx = gTouchInfo[idx].x;
        u8 by = gTouchInfo[idx].y;

        oldx = mDragX;
        oldy = mDragY;
        mDragX = (bx << 12) + mGrabOffsetX;
        mDragY = mGrabOffsetY + (by << 12);
        if (mDragY <= FX32_CONST(148))
            mDragY = FX32_CONST(148);
        if (mDragX <= FX32_CONST(32))
            mDragX = FX32_CONST(32);
        if (mDragX >= FX32_CONST(224))
            mDragX = FX32_CONST(224);
        if (mDragY >= FX32_CONST(184))
            mDragY = FX32_CONST(184);
        dx = (mDragX - oldx) >> 12;
        dy = (mDragY - oldy) >> 12;
        dy2 = dy * dy;
        if (cstd::sqrt((dx * dx + dy2)) <= 1) {
            mDragX = oldx;
            mDragY = oldy;
            return;
        }
        diff = (mDragY - mSwingReferenceY) >> 12;
        if (mSwingState == CURLING2_SWING_READY) {
            PlayBank2AtScreenX(NCS_SE_MGT_CUR_TOUCH_BAR, mDragX);
            mSwingState = CURLING2_SWING_STROKE;
            mLastSwingDeltaY = (mDragY - mSwingReferenceY) >> 12;
            mSwingReferenceY = mDragY;
        } else if (mSwingState == CURLING2_SWING_REVERSED) {
            if (mLastSwingDeltaY * diff > 0) {
                if (diff < 0)
                    diff = -diff;
                if (diff >= CURLING2_SWING_REVERSE_PX)
                    mSwingState = CURLING2_SWING_READY;
            } else {
                mLastSwingDeltaY = diff;
                mSwingReferenceY = mDragY;
            }
        } else {
            if (mLastSwingDeltaY * diff < 0)
                mSwingState = CURLING2_SWING_REVERSED;
            mLastSwingDeltaY = (mDragY - mSwingReferenceY) >> 12;
            mSwingReferenceY = mDragY;
        }
        oldAng = mThrowAngle;
        dx >>= 1;
        mThrowAngle = cstd::atan2(dy, dx);
        {
            u16 a = mThrowAngle;

            if (a <= DEG(180) && a >= DEG(90)) {
                mThrowAngle = DEG(180);
            } else if (a <= DEG(90)) {
                mThrowAngle = 0;
            }
        }
        mThrowAngle = (mThrowAngle + oldAng) >> 1;
        mag = cstd::sqrt((dx * dx + dy2)) * CURLING2_SWING_SPEED_GAIN;
        mag = (mag << 12) >> 4;
        if (mag >= CURLING2_MAX_SWING_SPEED)
            mag = CURLING2_MAX_SWING_SPEED;
        if (mag > mThrowSpeed)
            mThrowSpeed = mag;
        if (mThrowSpeed > mag)
            mThrowSpeed -= (mThrowSpeed - mag) >> 1;
        {
            int j = gActivePlayerSlot;
            int ay = (mDragY >> 12) - gTouchInfo[j].y;
            int ax = (mDragX >> 12) - gTouchInfo[j].x;

            mGrabOffsetX = ax << 12;
            mGrabOffsetY = ay << 12;
        }
        return;
    }
    mDragState = CURLING2_DRAG_BEGIN;
    mCursorVisible = 1;
}

void dScMgCurling2_c::DragBegin() {
    int idx;
    int flag = 0;
    int x;
    int y;

    idx = gActivePlayerSlot;
    if (gTouchInfo[idx].held != 0) {
        if (gTouchInfo[idx].edge != 0)
            flag = 1;
    }
    if (flag == 0)
        return;

    x = (mDragX >> 0xc) - gTouchInfo[idx].x;
    y = (mDragY >> 0xc) - gTouchInfo[idx].y;

    mGrabOffsetX = x << 0xc;
    mGrabOffsetY = y << 0xc;
    mDragState = CURLING2_DRAG_UPDATE;
    mThrowAngle = DEG(270);

    if (sndCooldown == 0) {
        PlayBank2AtScreenX(NCS_SE_MGS_TUKAMU, mDragX);
        sndCooldown = CURLING2_HIT_SOUND_COOLDOWN;
    }

    mUnusedDragX = 0;
    mUnusedDragY = 0;
    mGrabX = mDragX + mGrabOffsetX;
    mSwingReferenceY = mDragY + mGrabOffsetY;
    mLastSwingDeltaY = CURLING2_NONE;
    mSwingState = CURLING2_SWING_READY;
}

void dScMgCurling2_c::DrawCounter() {
    int left;
    if (mCounterVisible == 0)
        return;
    left = CURLING2_NUM_THROWS - thrown;
    if (left < 0)
        left = 0;
    Mg_RenderSubSpriteMtx(&sCurling2StoneSprite, CURLING2_LEFT_STONE_X, CURLING2_LEFT_STONE_Y, 0);
    Mg_RenderSubSpriteMtx(sCurling2CounterSprites[GetGameLanguage()][1], CURLING2_LEFT_LABEL_X, CURLING2_LEFT_STONE_Y, 0);
    Mg_DrawBigNumber(CURLING2_LEFT_COUNT_X, CURLING2_LEFT_STONE_Y, left, 0, 0, 0, 0);
}

void dScMgCurling2_c::DrawStones() {
    int x, y;
    int i;

    for (i = 0; i < STONE_NUM; i++) {
        OamAttr *tex;
        if (mStone[i].active == 0)
            continue;
        if (mStone[i].visible == 0)
            continue;
        x = mStone[i].x >> 12;
        y = mStone[i].y >> 12;
        if (mStone[i].target != 0)
            tex = &sCurling2TargetStoneSprite;
        else
            tex = &sCurling2StoneSprite;
        RenderOamBothScreens(tex, x, y, -1, 1, 0);
        RenderOamBothScreens(&sCurling2StonesSprites, x, y + CURLING2_SHADOW_DY, -1, CURLING2_SHADOW_PRIORITY, 0);
    }
}

void dScMgCurling2_c::SeparateStones(int stoneIndex) {
    int hitIndex;
    int nextIndex;
    int dx;
    int dy;
    int distance;
    u16 contactAngle;

    for (hitIndex = 0; hitIndex < STONE_NUM; hitIndex++) {
        if (mStone[hitIndex].active == 0)
            continue;
        if (stoneIndex == hitIndex)
            continue;
        dx = (mStone[hitIndex].x - mStone[stoneIndex].x) >> 12;
        dy = (mStone[hitIndex].y - mStone[stoneIndex].y) >> 12;
        distance = cstd::sqrt((dx * dx + dy * dy));
        contactAngle = cstd::atan2(dy, dx);
        if (distance > CURLING2_STONE_DIAMETER)
            continue;
        {
            int contactCos;
            int contactSin;
            int separationX;
            int separationY;

            contactCos = FX_CosIdx(contactAngle >> 4);
            separationX = FX_MUL(contactCos, CURLING2_STONE_SEPARATION);
            mStone[hitIndex].x = mStone[stoneIndex].x + (separationX << 12);
            contactSin = FX_SinIdx(contactAngle >> 4);
            separationY = FX_MUL(contactSin, CURLING2_STONE_SEPARATION);
            mStone[hitIndex].y = mStone[stoneIndex].y + (separationY << 12);
            for (nextIndex = 0; nextIndex < STONE_NUM; nextIndex++) {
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
                if (nextDistance > CURLING2_STONE_DIAMETER)
                    continue;
                {
                    int nextContactCos;
                    int nextContactSin;
                    int nextSeparationX;
                    int nextSeparationY;

                    nextContactCos = FX_CosIdx(nextContactAngle >> 4);
                    nextSeparationX = FX_MUL(nextContactCos, CURLING2_STONE_SEPARATION);
                    mStone[nextIndex].x = mStone[hitIndex].x + (nextSeparationX << 12);
                    nextContactSin = FX_SinIdx(nextContactAngle >> 4);
                    nextSeparationY = FX_MUL(nextContactSin, CURLING2_STONE_SEPARATION);
                    mStone[nextIndex].y = mStone[hitIndex].y + (nextSeparationY << 12);
                    PlayBank2AtScreenX(NCS_SE_MGT_CUR_KORA_CLASH, mStone[stoneIndex].x);
                    SpawnValue(stoneIndex, hitIndex);
                    return;
                }
            }
            return;
        }
    }
}

void dScMgCurling2_c::ResolveStoneCollision(int stoneIndex) {
    long long wideContactSin;
    long long wideContactCos;
    int hitIndex;
    int dx;
    int dy;

    for (hitIndex = 0; hitIndex < STONE_NUM; hitIndex++) {
        if (mStone[hitIndex].active == 0)
            continue;
        if (stoneIndex == hitIndex)
            continue;
        if (mStone[hitIndex].state == CURLING2_STONE_WAIT)
            continue;
        if (mStone[hitIndex].state == CURLING2_STONE_STEER)
            continue;
        dy = mStone[hitIndex].y;
        dx = mStone[hitIndex].x - mStone[stoneIndex].x;
        dy -= mStone[stoneIndex].y;
        if ((cstd::sqrt(((long long)dx * dx + (long long)dy * dy)) >> 12) >= CURLING2_STONE_DIAMETER)
            continue;
        {
            int hitVelocityX;
            int hitVelocityY;
            u16 contactAngle;
            u16 relativeAngle;
            int relativeAngleIndex;
            int relativeCos;
            int relativeSin;
            int contactSin;
            int contactCos;
            int movingNormal;
            int movingTangent;
            int hitNormal;
            int hitTangent;
            int pixelY;
            int xi;
            int *pHitX;
            int *pX;
            int *pHitY;

            dx = mStone[hitIndex].x - mStone[stoneIndex].x;
            dy = mStone[hitIndex].y - mStone[stoneIndex].y;
            pHitX = &mStone[hitIndex].x;
            pX = &mStone[stoneIndex].x;
            pHitY = &mStone[hitIndex].y;
            contactAngle = cstd::atan2(dy, dx);
            u16 &hitAngle = mStone[hitIndex].angle;
            relativeAngle = mStone[stoneIndex].angle - contactAngle;
            relativeAngleIndex = (relativeAngle >> 4) * 2;
            relativeCos = FX_SinCosTable_[relativeAngleIndex + 1];
            relativeSin = FX_SinCosTable_[relativeAngleIndex];
            movingNormal = FX_MUL(relativeCos, mStone[stoneIndex].speed);
            movingTangent = FX_MUL(relativeSin, mStone[stoneIndex].speed);
            relativeAngle = mStone[hitIndex].angle - contactAngle;
            relativeAngleIndex = (relativeAngle >> 4) * 2;
            relativeCos = FX_SinCosTable_[relativeAngleIndex + 1];
            relativeSin = FX_SinCosTable_[relativeAngleIndex];
            hitNormal = FX_MUL(relativeCos, mStone[hitIndex].speed);
            contactSin = FX_SinIdx(contactAngle >> 4);
            contactCos = FX_CosIdx(contactAngle >> 4);
            hitTangent = FX_MUL(relativeSin, mStone[hitIndex].speed);
            wideContactCos = (long long)contactCos;
            dy = (int)((wideContactCos * hitNormal + FX32_CONST(0.5)) >> 12) -
                 FX_MUL(contactSin, movingTangent);
            wideContactSin = (long long)contactSin;
            dx = (int)((wideContactSin * hitNormal + FX32_CONST(0.5)) >> 12) +
                 FX_MUL(contactCos, movingTangent);
            hitVelocityX = FX_MUL(contactCos, movingNormal) - FX_MUL(contactSin, hitTangent);
            hitVelocityY = (int)((wideContactSin * movingNormal + FX32_CONST(0.5)) >> 12) +
                           FX_MUL(contactCos, hitTangent);
            mStone[stoneIndex].angle = cstd::atan2(dx, dy);
            mStone[stoneIndex].speed = cstd ::sqrt(((long long)dy * dy + (long long)dx * dx));
            mStone[stoneIndex].x = mStone[hitIndex].x - FX_MUL(contactCos, FX32_CONST(27));
            mStone[stoneIndex].y =
                mStone[hitIndex].y - (int)((wideContactSin * FX32_CONST(27) + FX32_CONST(0.5)) >> 12);
            xi = mStone[stoneIndex].x >> 12;
            pixelY = mStone[stoneIndex].y >> 12;
            if (xi - CURLING2_STONE_RADIUS < 0) {
                xi = mStone[stoneIndex].x - FX32_CONST(12);
                *pHitX += xi;
                mStone[stoneIndex].x = FX32_CONST(12);
            }
            if (xi + CURLING2_STONE_RADIUS > CURLING2_SHEET_W) {
                *pHitX += mStone[stoneIndex].x - FX32_CONST(244);
                mStone[stoneIndex].x = FX32_CONST(244);
            }
            if (pixelY - CURLING2_STONE_RADIUS < -CURLING2_SHEET_TOP) {
                mStone[stoneIndex].y = -FX32_CONST(212);
                *pHitY = mStone[stoneIndex].y + FX32_CONST(24);
            }
            hitAngle = cstd::atan2(hitVelocityY, hitVelocityX);
            mStone[hitIndex].speed = cstd::sqrt(
                ((long long)hitVelocityX * hitVelocityX + (long long)hitVelocityY * hitVelocityY));
            mStone[stoneIndex].state = CURLING2_STONE_SLIDE;
            mStone[hitIndex].state = CURLING2_STONE_SLIDE;
            if (mStone[hitIndex].speed >= FX32_CONST(3.5)) {
                mStone[hitIndex].fast = 1;
            } else {
                mStone[hitIndex].fast = 0;
            }
            PlayBank2AtScreenX(NCS_SE_MGT_CUR_KORA_CLASH, *pX);
            SpawnValue(stoneIndex, hitIndex);
            return;
        }
    }
}

void dScMgCurling2_c::StoneSpin(int stoneIndex) {
    int cosHeading = FX_CosIdx(mStone[stoneIndex].angle >> 4);
    int speed = mStone[stoneIndex].speed;
    mStone[stoneIndex].spinVel = -FX_MUL(cosHeading, speed) >> 2;
}

void dScMgCurling2_c::StoneSteer(int stoneIndex) {
    u8 playerSlot = gActivePlayerSlot;
    if (gTouchInfo[playerSlot].held != 0) {
        int grabX = mStone[stoneIndex].grabX;
        mStone[stoneIndex].x = grabX + (gTouchInfo[playerSlot].x << 12);
        int stoneXPixels = mStone[stoneIndex].x >> 12;
        if (stoneXPixels < CURLING2_STONE_MIN_X)
            mStone[stoneIndex].x = FX32_CONST(14);
        if (stoneXPixels > CURLING2_STONE_MAX_X)
            mStone[stoneIndex].x = FX32_CONST(242);
        int stoneX = mStone[stoneIndex].x >> 12;
        int grabXPixels = stoneX - gTouchInfo[playerSlot].x;
        int stoneY = mStone[stoneIndex].y >> 12;
        int grabYPixels = stoneY - gTouchInfo[playerSlot].y;
        mStone[stoneIndex].grabX = grabXPixels << 12;
        mStone[stoneIndex].grabY = grabYPixels << 12;
    } else {
        mStone[stoneIndex].state = CURLING2_STONE_WAIT;
        int dx = (mDragX - mStone[stoneIndex].x) >> 12;
        int stoneY = mStone[stoneIndex].y;
        int dy = (mDragY - stoneY) >> 12;
        if (dx < -CURLING2_GRAB_HALF_W)
            return;
        if (dx > CURLING2_GRAB_HALF_W)
            return;
        if (dy < -CURLING2_GRAB_HALF_H)
            return;
        if (dy > CURLING2_GRAB_HALF_H)
            return;
        mDragY = stoneY + FX32_CONST(21);
    }
}

void dScMgCurling2_c::StoneRest(int i) {
    ResolveStoneCollision(i);
}

void dScMgCurling2_c::StoneSlide(int stoneIndex) {
    int zi;
    int x;
    int z;
    int xi;
    int v;
    int p;
    int w;
    int *pd;
    int cosAngle;
    int sinAngle;

    cosAngle = FX_CosIdx(mStone[stoneIndex].angle >> 4);
    mStone[stoneIndex].x += FX_MUL(cosAngle, mStone[stoneIndex].speed);
    sinAngle = FX_SinIdx(mStone[stoneIndex].angle >> 4);
    mStone[stoneIndex].y += FX_MUL(sinAngle, mStone[stoneIndex].speed);
    mStone[stoneIndex].spinAngle += mStone[stoneIndex].spinVel;

    x = mStone[stoneIndex].x;
    z = mStone[stoneIndex].y;
    xi = x >> 12;
    zi = z >> 12;

    if (xi + CURLING2_STONE_RADIUS >= CURLING2_SHEET_W) {
        mStone[stoneIndex].angle = DEG(180) - mStone[stoneIndex].angle;
        mStone[stoneIndex].x = FX32_CONST(244);
        PlayBank2AtScreenX(NCS_SE_MGS_KORHIT, mStone[stoneIndex].x);
    } else if (xi - CURLING2_STONE_RADIUS < 0) {
        mStone[stoneIndex].angle = DEG(180) - mStone[stoneIndex].angle;
        mStone[stoneIndex].x = FX32_CONST(12);
        PlayBank2AtScreenX(NCS_SE_MGS_KORHIT, mStone[stoneIndex].x);
    }

    if (zi + CURLING2_STONE_RADIUS > CURLING2_SHEET_BOTTOM) {
        mStone[stoneIndex].angle = -mStone[stoneIndex].angle;
        mStone[stoneIndex].y = FX32_CONST(180);
        PlayBank2AtScreenX(NCS_SE_MGS_KORHIT, mStone[stoneIndex].x);
    } else if (zi - CURLING2_STONE_RADIUS < -CURLING2_SHEET_TOP) {
        mStone[stoneIndex].angle = -mStone[stoneIndex].angle;
        mStone[stoneIndex].y = -FX32_CONST(212);
        PlayBank2AtScreenX(NCS_SE_MGS_KORHIT, mStone[stoneIndex].x);
    }

    zi = mStone[stoneIndex].speed;
    v = zi >> 9;
    if (v <= CURLING2_MIN_FRICTION)
        v = CURLING2_MIN_FRICTION;

    mStone[stoneIndex].speed -= v;
    pd = &mStone[stoneIndex].speed;
    if (mStone[stoneIndex].speed <= 0) {
        mStone[stoneIndex].speed = 0;
        mStone[stoneIndex].state = CURLING2_STONE_REST;
    }

    ResolveStoneCollision(stoneIndex);
    StoneSpin(stoneIndex);

    v = *pd;
    w = -CURLING2_GLIDE_PARAM_MAX - ((CURLING2_GLIDE_SPEED_FULL - (v >> 8)) * -CURLING2_GLIDE_PARAM_MAX) / CURLING2_GLIDE_SPEED_FULL;
    p = v >> 7;
    if (p >= CURLING2_MAX_VOLUME)
        p = CURLING2_MAX_VOLUME;
    mStone[stoneIndex].snd = Sound_KeepLoopingWithTrackParams(mStone[stoneIndex].snd, NCS_SEQARC_SYSTEM, NCS_SE_MGT_CUR_KORA_GLIDE_LV, CURLING2_GLIDE_TRACK, p, w,
                                           ScreenXToPan(mStone[stoneIndex].x), 0);
}

void dScMgCurling2_c::StoneWait(int idx) {
    if (mDragState != CURLING2_DRAG_UPDATE)
        return;

    int v = (mDragX - mStone[idx].x) >> 12;
    int w = (mDragY - mStone[idx].y) >> 12;
    if (v < -CURLING2_GRAB_HALF_W)
        return;
    if (v > CURLING2_GRAB_HALF_W)
        return;
    if (w < -CURLING2_GRAB_HALF_H)
        return;
    if (w > CURLING2_GRAB_HALF_H)
        return;

    mStone[idx].state = CURLING2_STONE_SLIDE;
    mStone[idx].angle = mThrowAngle;
    mStone[idx].speed = mThrowSpeed;

    if (mThrowAngle < DEG(213.75) || mThrowAngle > DEG(326.25)) {
        if (mThrowAngle >= DEG(90) && mThrowAngle <= DEG(213.75)) {
            mThrowAngle = DEG(213.75);
        } else {
            mThrowAngle = DEG(326.25);
        }
        mStone[idx].angle = mThrowAngle;
    }

    if (mThrowSpeed >= FX32_CONST(3.5)) {
        mStone[idx].fast = 1;
    } else {
        mStone[idx].fast = 0;
    }

    spawning = 1;
    mSpawnTimer = 0;
    combo = 0;
    mUnusedStoneFlagA = 0;
    mUnusedStoneFlagB = 0;
    SeparateStones(idx);

    int vol = CURLING2_MAX_VOLUME;
    if (mStone[idx].fast == 0)
        vol = CURLING2_HALF_VOLUME;
    PlayBank2WithTrackParams(NCS_SE_MGS_KORAAT, CURLING2_HIT_TRACK, vol, 0, ScreenXToPan(mStone[idx].x));
}

void dScMgCurling2_c::NextStone() {
    if (spawning == 0)
        return;
    if (mSpawnTimer != 0) {
        mSpawnTimer--;
        if ((s16)mSpawnTimer <= 0) {
            mSpawnTimer = 0;
        }
        return;
    }
    spawning = 0;
    {
        int n = thrown;
        if (n >= CURLING2_NUM_THROWS)
            return;
        mStone[n].active = 1;
        mStone[n].visible = 1;
        mStone[n].x = FX32_CONST(128);
        mStone[n].y = FX32_CONST(128);
        mStone[n].timer = 0;
        mStone[n].fast = 0;
        mStone[n].state = CURLING2_STONE_WAIT;
        mStone[n].target = 0;
        mStone[n].unusedFlag = 0;
        if (thrown == 0) {
            SeedStones();
        } else {
            Sound::PlayBank2_2D(NCS_SE_MGS_RESET_BAR);
        }
        thrown += 1;
        mDragX = FX32_CONST(128);
        mDragY = FX32_CONST(176);
        mDragState = CURLING2_DRAG_BEGIN;
        mCursorVisible = 1;
        ClearStoneFlags();
    }
}

void dScMgCurling2_c::SeedStones() {
    int i;
    for (i = 0; i < CURLING2_NUM_SEED_STONES; i++) {
        mStone[i + CURLING2_NUM_THROWS].active = 1;
        mStone[i + CURLING2_NUM_THROWS].visible = 1;
        mStone[i + CURLING2_NUM_THROWS].x = sCurling2SeedStoneX[i] << 0xc;
        mStone[i + CURLING2_NUM_THROWS].y = (-(sCurling2SeedStoneY[i] + CURLING2_SEED_Y_OFFSET)) << 12;
        mStone[i + CURLING2_NUM_THROWS].state = CURLING2_STONE_REST;
        mStone[i + CURLING2_NUM_THROWS].speed = 0;
        mStone[i + CURLING2_NUM_THROWS].target = 1;
    }
}

void dScMgCurling2_c::ClearStoneFlags() {
    int i;
    for (i = 0; i < STONE_NUM; i++) {
        mStone[i].unusedFlag = 0;
    }
}

void dScMgCurling2_c::Idle() {}

void dScMgCurling2_c::EndRound() {
    int i;
    if (mStateTimer != 0) {
        mStateTimer -= 1;
        if ((s16)mStateTimer <= 0)
            mStateTimer = 0;
        return;
    }

    if (Mg_IsNewRecord() != 0) {
        gameOver = 0;
        mState = CURLING2_IDLE;
        Mg_SetSharedState(MG_STATE_RESULTS);
    } else {
        mState = CURLING2_IDLE;
        Mg_SetSharedState(MG_STATE_RESULTS);
    }
    mPromptEnabled = 0;
    mCursorVisible = 0;
    for (i = 0; i < STONE_NUM; i++) {
        mStone[i].visible = 0;
    }
    mCounterVisible = 0;
}

void dScMgCurling2_c::NextThrow() {
    int i;
    AgeMarks();
    if (mStateTimer != 0) {
        mStateTimer -= 1;
        if ((s16)mStateTimer <= 0)
            mStateTimer = 0;
        return;
    }
    mState = CURLING2_PLAY;
    if (thrown >= CURLING2_NUM_THROWS) {
        mState = CURLING2_END_ROUND;
        mStateTimer = CURLING2_STATE_DELAY;
        gameOver = 1;
        Sound::PlayBank2_2D(NCS_SE_MGS_END_WHIST);
    }
    for (i = 0; i < CURLING2_NUM_THROWS; i++) {
        mMark[i].x = 0;
        mMark[i].y = 0;
        mMark[i].value = 0;
        mMark[i].countdown = 0;
        mMark[i].drawn = 0;
        mMark[i].enable = 0;
    }
    NextStone();
}

void dScMgCurling2_c::Play() {
    if (mStateTimer != 0) {
        mStateTimer--;
        return;
    }
    if (mPromptBlinkCount == 0) {
        mPromptEnabled = 1;
        mPromptBlinkCount = 1;
        mPromptBlinkTimer = 0;
    }
    if (sndCooldown != 0)
        sndCooldown--;
    (this->*sCurling2DragTable[mDragState])();

    {
        int count = 0;
        int i = 0;
        for (; i < STONE_NUM; i++) {
            if (mStone[i].active != 0) {
                mStone[i].prevX = mStone[i].x;
                mStone[i].prevY = mStone[i].y;
                if (mStone[i].timer != 0)
                    mStone[i].timer--;
                (this->*sCurling2StoneTable[mStone[i].state])(i);
                if (mStone[i].state != CURLING2_STONE_REST)
                    count++;
            }
        }
        if (count != 0)
            return;
    }
    mState = CURLING2_NEXT_THROW;
    mStateTimer = CURLING2_STATE_DELAY;
}

void dScMgCurling2_c::BeginRound() {
    ResetGame();
    spawning = 1;
    mSpawnTimer = 0;
    mCounterVisible = 1;
    NextStone();
    mState = CURLING2_PLAY;
}

void dScMgCurling2_c::Scroll() {
    int idx;

    if (scrollIdx == CURLING2_NONE) {
        scrollIdx = 0;
    } else {
        idx = MG_RAND(CURLING2_NUM_SCROLL_SETS);
        if (scrollIdx == idx) {
            idx += MG_RAND(CURLING2_NUM_SCROLL_SETS - 1) + 1;
            if (idx >= CURLING2_NUM_SCROLL_SETS)
                idx -= CURLING2_NUM_SCROLL_SETS;
        }
        scrollIdx = idx;
    }

    bg2x = sCurling2ScrollX[scrollIdx * 2];
    bg2y = sCurling2ScrollY[scrollIdx * 2];
    bg0x = sCurling2ScrollX[scrollIdx * 2 + 1];
    bg0y = sCurling2ScrollY[scrollIdx * 2 + 1];

    SetBg2Offset(CURLING2_BG_CENTER - bg2x, CURLING2_BG_CENTER - bg2y);

    if (scrollIdx == 0) {
        gMainScreenLayers &= ~DISPLAY_LAYER_BG0;
        return;
    }
    SetBg0Offset(CURLING2_BG_CENTER - bg0x, CURLING2_BG_CENTER - bg0y);
    gMainScreenLayers |= DISPLAY_LAYER_BG0;
}

void dScMgCurling2_c::ResetScroll() {
    scrollIdx = CURLING2_NONE;
}

void dScMgCurling2_c::ResetGame() {
    int i;
    for (i = 0; i < STONE_NUM; i++) {
        mStone[i].x = 0;
        mStone[i].y = 0;
        mStone[i].speed = 0;
        mStone[i].prevX = 0;
        mStone[i].prevY = 0;
        mStone[i].snd = 0;
        mStone[i].spinVel = 0;
        mStone[i].spinAngle = 0;
        mStone[i].angle = 0;
        mStone[i].state = CURLING2_STONE_WAIT;
        mStone[i].active = 0;
        mStone[i].visible = 0;
    }

    for (i = 0; i < CURLING2_NUM_THROWS; i++) {
        mMark[i].x = 0;
        mMark[i].y = 0;
        mMark[i].value = 0;
        mMark[i].countdown = 0;
        mMark[i].enable = 0;
        mMark[i].drawn = 0;
    }

    mSpawnTimer = 0;
    thrown = 0;
    mDragX = 0;
    mDragY = 0;
    mGrabOffsetX = 0;
    mGrabOffsetY = 0;
    mThrowSpeed = 0;
    mThrowAngle = 0;
    mDragState = CURLING2_DRAG_BEGIN;
    mCursorVisible = 0;
    spawning = 0;
    gameOver = 0;
    mStateTimer = 0;
    mUnusedThrowWord = 0;
    sndCooldown = 0;
    Mg_SubmitScore(0);
    ClearValues();
}

void dScMgCurling2_c::StartRound(int ) {
    mState = CURLING2_BEGIN_ROUND;
    ResetGame();
    Scroll();
    G2_SetBlendAlpha(0, CURLING2_BLEND_PLANE2_MAIN, CURLING2_BLEND_EV1, CURLING2_BLEND_EV2);
    G2S_SetBlendAlpha(0, CURLING2_BLEND_PLANE2_SUB, CURLING2_BLEND_EV1, CURLING2_BLEND_EV2);
    mTopRecord = Mg_GetTopRecord();
}

s32 dScMgCurling2_c::Render() {
    Mg_DrawTopLeftCounter(Mg_GetTopRecord());
    DrawMarks();
    DrawCounter();
    DrawStones();
    DrawValues();
    DrawPieces();
    DrawCursor();
    return 1;
}

s32 dScMgCurling2_c::Behavior() {
    (this->*sCurling2BehaviorTable[mState])();
    StepPieces();
    AgeValues();
    return 1;
}

s32 dScMgCurling2_c::InitResources() {
    char *r6 = (char *)Ov004_LoadFileByPath(&sCurling2BgJokyuNcgPath);
    void *f;
    void *c7;
    void *c8;
    volatile u16 bg2Fill;
    volatile u16 bg0Fill;

    if (r6 == 0)
        return 0;

    gMainScreenLayers |= DISPLAY_LAYER_BG3;
    G2_SetBG3Priority(CURLING2_BG_PRIORITY);
    G2_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9000,
                         GX_BG_CHARBASE_0x20000);
    DecompressLZ16(r6, G2_GetBG3CharPtr());

    f = LoadFile(ASSET_D_2D_MG_BG_JOKYU_CURLING_NCL_BIN);
    GX_LoadBGPltt(f, CURLING2_BG_PLTT_OFFSET, CURLING2_BG_PLTT_BYTES);
    Deallocate(f);

    f = LoadFile(ASSET_D_2D_MG_BG_JOKYU_CURLING1_NSC_BIN);
    GX_LoadBG3Scr(f, 0, CURLING2_SCREEN_BYTES);
    Deallocate(f);

    gMainScreenLayers |= DISPLAY_LAYER_BG2;
    G2_SetBG2Priority(CURLING2_BG_PRIORITY);
    G2_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_512x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xa000,
                         GX_BG_CHARBASE_0x20000);

    f = LoadFile(ASSET_D_2D_MG_BG_JOKYU_CURLING1_MATO_NSC_BIN);
    {
        char *b = (char *)G2_GetBG2ScrPtr();
        bg2Fill = CURLING2_BG_FILL;
        MI_CpuFill16(b, bg2Fill, CURLING2_FILL_BYTES);
    }
    GX_LoadBG2Scr(f, 0, CURLING2_SCREEN_BYTES);

    G2_SetBG0Priority(CURLING2_BG_PRIORITY);
    G2_SetBG0Control(GX_BG_SCRSIZE_TEXT_512x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xb000,
                     GX_BG_CHARBASE_0x20000, GX_BG_EXTPLTT_01);
    {
        char *b = (char *)G2_GetBG0ScrPtr();
        bg0Fill = CURLING2_BG_FILL;
        MI_CpuFill16(b, bg0Fill, CURLING2_FILL_BYTES);
    }
    GX_LoadBG0Scr(f, 0, CURLING2_SCREEN_BYTES);
    Deallocate(f);

    c7 = LoadFile(ASSET_D_2D_MG_CURLING_NCG_BIN);
    c8 = LoadFile(ASSET_D_2D_MG_CURLING_NCL_BIN);
    DecompressLZ16(c7, G2_GetOBJCharPtr());
    GX_LoadOBJPltt(c8, 0, CURLING2_OBJ_PLTT_BYTES);

    gSubScreenLayers |= DISPLAY_LAYER_BG2;
    G2S_SetBG2Priority(CURLING2_BG_PRIORITY);
    G2S_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x4000,
                          GX_BG_CHARBASE_0x14000);
    DecompressLZ16(r6, G2S_GetBG2CharPtr());

    f = LoadFile(ASSET_D_2D_MG_BG_JOKYU_CURLING_NCL_BIN);
    GXS_LoadBGPltt(f, CURLING2_BG_PLTT_OFFSET, CURLING2_BG_PLTT_BYTES);
    Deallocate(f);

    f = LoadFile(ASSET_D_2D_MG_BG_JOKYU_CURLING2_NSC_BIN);
    GXS_LoadBG2Scr(f, 0, CURLING2_SCREEN_BYTES);
    Deallocate(f);

    Ov004_Deallocate(r6);

    DecompressLZ16(c7, G2S_GetOBJCharPtr());
    GXS_LoadOBJPltt(c8, 0, CURLING2_OBJ_PLTT_BYTES);
    Deallocate(c7);
    Deallocate(c8);

    ResetGame();
    ResetScroll();
    Scroll();
    spawning = 1;
    mSpawnTimer = 0;
    mCounterVisible = 1;
    NextStone();
    SeedPieces();
    mState = CURLING2_PLAY;
    Mg_SetTopScreenYOffset(CURLING2_TOP_SCREEN_Y_OFFSET);
    mStateTimer = CURLING2_STATE_DELAY;
    mRunDuringFade = 1;
    G2_SetBlendAlpha(0, CURLING2_BLEND_PLANE2_MAIN, CURLING2_BLEND_EV1, CURLING2_BLEND_EV2);
    G2S_SetBlendAlpha(0, CURLING2_BLEND_PLANE2_SUB, CURLING2_BLEND_EV1, CURLING2_BLEND_EV2);
    mTopRecord = Mg_GetTopRecord();
    return 1;
}

void *dScMgCurling2_c_classInit() {
    return new dScMgCurling2_c;
}

BaseSpawnInfo<void> g_profile_MG_CURLING_J = {dScMgCurling2_c_classInit, 375, 375};

PMF0 sCurling2BehaviorTable[5] = {
    &dScMgCurling2_c::BeginRound, &dScMgCurling2_c::Play, &dScMgCurling2_c::NextThrow,
    &dScMgCurling2_c::EndRound,   &dScMgCurling2_c::Idle,
};
PMF1 sCurling2StoneTable[4] = {
    &dScMgCurling2_c::StoneWait,
    &dScMgCurling2_c::StoneSlide,
    &dScMgCurling2_c::StoneRest,
    &dScMgCurling2_c::StoneSteer,
};
PMF0 sCurling2DragTable[2] = {
    &dScMgCurling2_c::DragBegin,
    &dScMgCurling2_c::DragUpdate,
};
PMF sCurling2StepModeTable[3] = {
    &dScMgCurling2_c::PickStepMode,
    &dScMgCurling2_c::StepXOnly,
    &dScMgCurling2_c::StepXAndY,
};
PMF sCurling2StepXFastTable[4] = {
    &dScMgCurling2_c::StepXPickFast,
    &dScMgCurling2_c::StepXPushPosFast,
    &dScMgCurling2_c::StepXPushNegFast,
    &dScMgCurling2_c::StepXSettleFast,
};
PMF sCurling2StepXTable[4] = {
    &dScMgCurling2_c::StepXPick,
    &dScMgCurling2_c::StepXPushPos,
    &dScMgCurling2_c::StepXPushNeg,
    &dScMgCurling2_c::StepXSettle,
};
PMF sCurling2StepYTable[3] = {
    &dScMgCurling2_c::StepYRestart,
    &dScMgCurling2_c::StepYRampUp,
    &dScMgCurling2_c::StepYRampDown,
};
