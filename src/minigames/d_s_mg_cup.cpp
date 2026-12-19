//cpp
/* Shell game (MG_CUP). Three cups shuffle on the sub screen; touch the cup
 * containing the requested item.
 */

// leftovers:
// StateShuffle's fake-out angle bump keeps the full assignment; += changes its address calculation.

/* Runtime asset handles resolved through the overlay 0 file table. */
enum dScMgCup_c_AssetId {
    ASSET_D_2D_MG_BG_CUP2_1_NSC_BIN = 0x0029,
    ASSET_D_2D_MG_BG_CUP2_2_NSC_BIN = 0x002a,
    ASSET_D_2D_MG_BG_CUP_NCG_BIN = 0x002b,
    ASSET_D_2D_MG_BG_CUP_NCL_BIN = 0x002c,
    ASSET_D_2D_MG_CUP_NCG_BIN = 0x00c5,
    ASSET_D_2D_MG_CUP_NCL_BIN = 0x00c6
};

#define CUP_NUM_CUPS         3
#define CUP_FX_POOL_SIZE     32
#define CUP_FX_FRAMES_PER_ROW 6
#define CUP_FX_RISE          6       /* row 1 effects drift up this many Q12 units a frame */
#define CUP_FX_FRAME_DELAY   3
#define CUP_FX_FIRST_FRAME   5       /* row 0 plays frames 5 down to 0 */
#define CUP_FX_FIRST_FRAME_ROW1 7    /* row 1 plays frames 7 down to 0 */
#define CUP_NO_REVEAL        0xff
#define CUP_OAM_LIST_END     0xffff  /* attr3 that ends a DrawOamList run */
#define CUP_HIT_RIGHT        0x10    /* a touch this far (pixels) from a cup's position still hits it */
#define CUP_HIT_LEFT         0x28
#define CUP_HIT_BELOW        0x18
#define CUP_HIT_ABOVE        0x20
#define CUP_SHUFFLE_VOLUME_MAX 0x1f4
#define CUP_SHUFFLE_LIFT     FX32_CONST(20) /* the cups swing this far (Q12) around the middle */
#define CUP_DELAY_HALF_S     30
#define CUP_DELAY_1S         60
#define CUP_DELAY_2_5S       150
#define CUP_NUM_SHUFFLE_OFFSETS 8 /* entries of sCupShuffleOffsets; the sparkle index wraps through them */
#define CUPFX_KIND_SPARKLE   2  /* CupFx_Spawn kind that becomes row 1 (the rising sparkle) */
/* mAnim: indices into sCupAnimTable */
#define CUP_ANIM_SHOW_FILLED     3  /* a cup that holds something, shown at the start */
#define CUP_BUTTON_ROW_Y 0xa0 /* retry and quit buttons share this y, px */
#define CUP_ANIM_RAISED_EMPTY    1  /* the empty cup lifts (GOTORI sound on frame 4) */
#define CUP_ANIM_REVEAL_EMPTY    2  /* revealing an empty cup */
#define CUP_ANIM_RAISED_FILLED   4  /* the filled cup lifts (GOTORI sound on frame 4) */
#define CUP_ANIM_REVEAL_FILLED   5  /* revealing a filled cup (YFALL sound on frame 6) */
#define CUP_ANIM_WIN             6  /* the chosen cup was right (YGENKI and YKJUMP sounds) */
/* mCupContents: 0 is empty; 1 and 2 are the two things the player may be asked to find */
#define CUP_CONTENT_SECOND       2  /* the content drawn with the recoloured sprite parts */
#define CUP_OAM_COLOR_FIRST      3  /* cParam of the sprite parts recoloured for CUP_CONTENT_SECOND ... */
#define CUP_OAM_COLOR_SECOND     4  /* ... and the cParam they get */
#define CUP_FAKEOUT_ROW          7  /* sCupRoundTable row from which a swap may be a fake-out */
#define CUP_SWAP_GAP_RANGE       24
#define CUP_MAX_SCRIPTED_SCORE   10 /* below this mHudScore the round row is the score; later rows are random */
#define CUP_RANDOM_ROWS          5  /* random rows are 5..9 */
#define CUP_RANDOM_ROW_BASE      5
#define CUP_TWO_CONTENT_SCORE    3  /* from this mHudScore on, the second content is in play */
#define CUP_START_STOCK          2  /* mCredits (the stock counter) at the start of a game */
#define CUP_BANNER_X             0x80
#define CUP_WHERE_BANNER_Y       0x38
#define CUP_LEVEL_BANNER_Y       0xa0
#define CUP_HINT_X               0x92 /* the "find this one" sprite */
#define CUP_HINT_Y               0x20
#define CUP_HINT_SECOND_FRAME    4
#define CUP_TALLY_X              0xe0
#define CUP_TALLY_Y              0x14
#define CUP_BG2_PRIORITY         3
#define CUP_BG_CHAR_OFFSET       0x4000
#define CUP_BG_PLTT_OFFSET       0x60
#define CUP_BG_PLTT_BYTES        0x1a0
#define CUP_OBJ_PLTT_BYTES       0xa0

#include "dScMgCup_c.h"
#include "nitro/hw/registers.h"
#include "types.h"
#include "decl_common.h"
#include "OamAttr.h"
#include "nitro/gx/gxcommon.h"
#include "SpawnInfo.h"
#include "PlayerInput.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "Sound.h"
#include "nitro/fx/fx_cp.h"
#include "mg_banner_ids.h"
#include "mg_limits.h"

/* Indices into sCupStateTable, named after the state each row runs. */
#define CUP_SETUP           0
#define CUP_PREPARE_SHUFFLE 1
#define CUP_SHUFFLE         2
#define CUP_WAIT_FOR_INPUT  3
#define CUP_SELECT          4
#define CUP_RESULT          5
#define CUP_FINISH          6
#define CUP_IDLE            7


/* sCupRoundTable: swap count, then two speed-row nibbles.
   StateSetup reads .swaps; SetupSwap reads .lo / .hi. */
typedef struct {
    u8 swaps;
    u8 lo : 4;
    u8 hi : 4;
} RoundRow;

/* The three rest positions, in Q12 screen coordinates. */
struct RestPos {
    s32 x, y;
};

/* The three possible pairs of slots to swap. */
struct IdxPair {
    s32 a, b;
};

typedef void (dScMgCup_c::*PMF)();

/* One step of sCupAnimTable. list is an OamAttr run ending at attr3
   0xffff (DrawOamList). ticks == 0 means Behavior does not advance. */
struct AnimStep {
    OamAttr *list;
    int ticks;
};

struct OamAttr;
#include "OAM.h"
#include "LevelRng.h"
#include "nitro/gx/gx_bgcnt.h"
#include "nitro/gx/gx_load.h"
#include "math/CalcLib.h"
#include "sound_data.h"

extern "C" {
struct OamAttr;
extern int sCupFxScales[];
extern unsigned char sCupFxFrameSprites[];
extern OamAttr *sCupFxSprites[];
extern int OamRender8_d_s_mg_cup(int show, struct OamAttr *attr, int a, int b, int c, int d, int e,
                                 int f);
extern int Mg_RenderSubSpriteScaled(void *a0, int a1, int a2, int a3, int a4, int a5,
                                    unsigned short a6);
extern RoundRow sCupRoundTable[];
extern s16 sCupShuffleSpeeds[];
extern IdxPair sCupSwapFirst[];
extern RestPos sCupHomePositions[];
extern void Mg_SetSharedState(int c);
extern void Mg_SubmitScore(int self);
extern void FreeGfxSlotsById(int arg);
struct CupShuffleOffset {
    s8 x, y;
};
extern CupShuffleOffset sCupShuffleOffsets[];
void Hud_RenderSprite(OamAttr *a0, int a1, int a2, int a3, int a4);
void Mg_DrawStockCounter(int count, int asIcons);
void Mg_DrawScoreTally(void *a, int b, int c, int d);
OamAttr sCupSelectHudSprite[3] = {
    {0x00e8, 0x41e5, 0x35b6, 0x0000},
    {0x40f8, 0x41dd, 0x35fc, 0x0000},
    {0x4000, 0x81e1, 0x35d8, 0xffff},
};
extern PMF sCupStateTable[];
extern AnimStep *sCupAnimTable[];
extern u8 gMainScreenLayers;
extern u8 gSubScreenLayers;
extern int gFrameStep;
extern unsigned int LoadCompressedFileAt(int, void *);
extern void *LoadFile(int);
}
int CupFx_FindFree(CupFx *fx, int kind, int x, int y);
extern int Sound_KeepLoopingWithTrackParams(int a, int b, int c, int d, int e, int f, int g, short h);
void CupFx_MoveForCup(CupFx *fx, int cup, int dx, int dy);
int CupFx_Spawn(CupFx *fx, int kind, int x, int y, signed char cup);
void CupFx_DrawForCup(CupFx *fx, int cup);
void CupFx_UpdateAll(CupFx *fx);
void CupFx_ClearAll(CupFx *fx);

#pragma defer_codegen off
/* Emit each function as it is read, so D1 lands ahead of D0. */

/* The body is empty: the compiler destroys mCup, mFx and mModel in reverse
   of the factory. The tracker and the base chain are the inlined
   dScMgSingle3DBase_c destructor. */
dScMgCup_c::~dScMgCup_c() {}

/* The effect slot's destructor, which __cxa_vec_cleanup runs on each of
   mFx. Empty, like its constructor. */
CupFx::~CupFx() {}

int CupFx_FindFree(CupFx *fx, int, int, int) {
    int slot;
    for (slot = 0; slot < CUP_FX_POOL_SIZE; slot++) {
        if (fx[slot].active == 0)
            break;
    }
    return slot;
}

void CupFx_MoveForCup(CupFx *fx, int cup, int dx, int dy) {
    int i;
    for (i = 0; i < CUP_FX_POOL_SIZE; i++) {
        if (fx[i].active != 0 && cup == fx[i].cup)
            fx[i].Move(dx, dy);
    }
}

int CupFx_Spawn(CupFx *fx, int kind, int x, int y, signed char cup) {
    int slot = CupFx_FindFree(fx, kind, x, y);
    if (slot >= 0 && slot < CUP_FX_POOL_SIZE) {
        fx[slot].Init(kind, x, y, cup);
        return slot;
    }
    return -1;
}

void CupFx_DrawForCup(CupFx *fx, int cup) {
    int i;
    for (i = 0; i < CUP_FX_POOL_SIZE; i++) {
        if (fx[i].active != 0 && cup == fx[i].cup)
            fx[i].Draw();
    }
}

void CupFx_UpdateAll(CupFx *fx) {
    int i;
    for (i = 0; i < CUP_FX_POOL_SIZE; i++) {
        if (fx[i].active)
            fx[i].Update();
    }
}

void CupFx_ClearAll(CupFx *fx) {
    int i;
    for (i = 0; i < CUP_FX_POOL_SIZE; i++)
        fx[i].active = 0;
}

void CupFx::Move(int dx, int dy) {
    if (kind != 1)
        return;
    x += dx;
    y += dy;
}

void CupFx::Draw() {
    int frameIndex = frame + row * CUP_FX_FRAMES_PER_ROW;
    OAM::Render(1, sCupFxSprites[sCupFxFrameSprites[frameIndex]], x >> 12, y >> 12, -1, -1,
                sCupFxScales[frameIndex], 0);
}

void CupFx::Update() {
    x += vx;
    y += vy;
    if (row != 0)
        y -= CUP_FX_RISE;
    if (DecIfAbove0_Byte(&delay))
        return;
    delay = CUP_FX_FRAME_DELAY;
    frame -= 1;
    if (frame < 0)
        active = 0;
}

void CupFx::Init(int kind, int x, int y, s8 cup) {
    if (kind == CUPFX_KIND_SPARKLE) {
        this->kind = 0;
        row = 1;
    } else {
        this->kind = (unsigned char)kind;
        row = 0;
    }
    this->cup = cup;
    active = 1;
    this->x = x;
    this->y = y;
    vx = 0;
    vy = 0;
    if (row != 0)
        frame = CUP_FX_FIRST_FRAME_ROW1;
    else
        frame = CUP_FX_FIRST_FRAME;
    delay = CUP_FX_FRAME_DELAY;
}

void dScMgCup_c::PlayAnimSound(int anim, int frame, int cup) {
    if (anim == CUP_ANIM_WIN) {
        if (frame == 4) { /* win animation frame that plays YGENKI */
            PlayBank2AtScreenX(NCS_SE_MGS_YGENKI, mCup[cup].x);
        } else if (frame == 5 || frame == 0xb) { /* the two jump frames of the win animation */
            PlayBank2AtScreenX(NCS_SE_MGS_YKJUMP, mCup[cup].x);
        }
    }
    if (anim == CUP_ANIM_REVEAL_FILLED && frame == 6 /* the cup lands */ && cup == mRevealCup) {
        PlayBank2AtScreenX(NCS_SE_MGS_YFALL, mCup[cup].x);
    }
    if (anim != CUP_ANIM_RAISED_EMPTY && anim != CUP_ANIM_RAISED_FILLED)
        return;
    if (frame != 4) /* the lift frame that plays GOTORI */
        return;
    Sound::PlayBank2_2D(NCS_SE_MGS_GOTORI);
}

void dScMgCup_c::DrawOamList(OamAttr *list, int x, int y, int scale, int cupContent) {
    GXOamAttr *entry;
    int content;
    int screenX;
    int screenY;

    entry = (GXOamAttr *)list;
    screenX = x >> 12;
    screenY = y >> 12;
    content = cupContent;
    scale = FX_Inv(scale);

    for (;;) {
        GXOamAttr *oam =
            (GXOamAttr *)Mg_RenderSubSpriteScaled(entry, screenX, screenY, -1, -1, scale, 0);
        if (oam != 0) {
            if (content == CUP_CONTENT_SECOND) {
                if (entry->cParam == CUP_OAM_COLOR_FIRST) {
                    oam->cParam = CUP_OAM_COLOR_SECOND;
                }
            }
        }
        if (entry->attr3 == CUP_OAM_LIST_END)
            break;
        entry++;
    }
}

void dScMgCup_c::UpdateAnim(int cupIndex) {
    if (mRevealRequested[cupIndex] == 0) {
        if (mCupContents[cupIndex] != 0)
            mAnim[cupIndex] = CUP_ANIM_RAISED_FILLED;
        else
            mAnim[cupIndex] = CUP_ANIM_RAISED_EMPTY;
    } else if (mCupContents[cupIndex] != 0) {
        mAnim[cupIndex] = CUP_ANIM_REVEAL_FILLED;
        if (mRevealCup == CUP_NO_REVEAL && mCorrect != 1)
            mRevealCup = cupIndex;
    } else {
        mAnim[cupIndex] = CUP_ANIM_REVEAL_EMPTY;
    }
    mFrame[cupIndex] = 0;
    mTick[cupIndex] = 0;
}

void dScMgCup_c::SetupSwap() {
    u32 rnd = RandomIntInternal(&gActorRng.value);
    u32 bits = rnd >> 0x10;
    int speedIndex;
    int swapPair;

    if (bits & 1) {
        speedIndex = sCupRoundTable[mRoundRow].hi;
    } else {
        speedIndex = sCupRoundTable[mRoundRow].lo;
    }

    speedIndex = speedIndex * 2;
    if (bits & 2) /* second random bit picks the odd entry of the speed pair */
        speedIndex += 1;

    mShuffleSpeed = sCupShuffleSpeeds[speedIndex];

    swapPair = (rnd >> 24) % CUP_NUM_CUPS; /* which cup pair swaps first */
    mSwapSlotA = sCupSwapFirst[swapPair].a;
    mSwapSlotB = sCupSwapFirst[swapPair].b;

    mMid.x = (sCupHomePositions[mSwapSlotB].x + sCupHomePositions[mSwapSlotA].x) / 2;
    mMid.y = (sCupHomePositions[mSwapSlotB].y + sCupHomePositions[mSwapSlotA].y) / 2;
    mHalfX = mMid.x - sCupHomePositions[mSwapSlotA].x;
    mShuffleAngle = 0;

    if ((mRoundRow == CUP_FAKEOUT_ROW && mSwapsRemaining == mFakeOutAt) ||
        (mRoundRow >= CUP_FAKEOUT_ROW && (((u32)RandomIntInternal(&gActorRng.value) >> 16) & 7) == 0)) /* later rows fake out 1 swap in 8 */
        mFakeOut = 1;
    else
        mFakeOut = 0;
}

void dScMgCup_c::StateIdle() {}

void dScMgCup_c::StateFinish() {
    mTimer -= 1;
    if (mTimer > 0)
        return;
    if (mCorrect != 0) {
        if (mHudScore < MG_COUNTER_MAX)
            mHudScore += 1;
        if (mHudScore > mBestHudScore)
            mBestHudScore = mHudScore;
        Mg_SetSharedState(MG_STATE_ROUND_CLEAR);
        mState = CUP_IDLE;
    } else {
        if (mCredits > 0) {
            StartRound(-1);
        } else {
            Mg_SetSharedState(MG_STATE_GAME_OVER);
            mState = CUP_IDLE;
        }
    }
}

void dScMgCup_c::StateResult() {
    int score;
    int i;

    mTimer = mTimer - 1;
    if (mTimer > 0)
        return;
    for (i = 0; i < CUP_NUM_CUPS; i++) {
        if (mRevealRequested[i] == 0) {
            mRevealRequested[i] = 1;
            UpdateAnim(i);
        }
    }
    score = mHudScore;
    if (mCorrect != 0) {
        mTimer = CUP_DELAY_1S;
        mModel.PlayCheer();
        score++;
    } else {
        SubCredits(1);
        if (mCredits > 0) {
            mTimer = CUP_DELAY_2_5S;
            mModel.PlayMiss();
        } else {
            mTimer = CUP_DELAY_HALF_S;
            mModel.PlayLose();
        }
        Sound_PlayBank2_2D(NCS_SE_MGM_HERU_HEART);
    }
    Mg_SubmitScore(score);
    mState = CUP_FINISH;
    mPromptEnabled = 0;
}

void dScMgCup_c::StateSelect() {
    int touchPressed = 0;
    unsigned int playerSlot = gActivePlayerSlot;
    int cup;
    unsigned char touchX;
    unsigned char touchY;
    TouchInfo *touch;

    if (gTouchInfo[playerSlot].held != 0 && gTouchInfo[playerSlot].edge != 0)
        touchPressed = 1;
    if (touchPressed == 0)
        return;

    touch = &gTouchInfo[playerSlot];
    touchX = touch->x;
    touchY = touch->y;

    for (cup = 0; cup < CUP_NUM_CUPS; cup++) {
        int dx = touchX - (mCup[cup].x >> 12);
        int dy = touchY - (mCup[cup].y >> 12);
        if (dx > CUP_HIT_RIGHT || dx < -CUP_HIT_LEFT || dy > CUP_HIT_BELOW || dy < -CUP_HIT_ABOVE)
            continue;

        mRevealRequested[cup] = 1;
        UpdateAnim(cup);

        if (mTargetContent == mCupContents[cup]) {
            mCorrect = 1;
            mAnim[cup] = CUP_ANIM_WIN;
        } else {
            mCorrect = 0;
        }

        mState = CUP_RESULT;
        mTimer = CUP_DELAY_1S;
        FreeGfxSlotsById(MG_BANNER_NONE);

        /* The ROM loads touch y and x before it stores mTouchLocked. Without
           the volatile reads mwcc folds the loads into the stores (8-11 of 97
           words differ for every statement order, by-value and by-reference
           inline setters on Presenter tried too). */
        {
            unsigned int currentPlayerSlot = gActivePlayerSlot;
            unsigned char lockedTouchY = gTouchInfo[currentPlayerSlot].y;
            unsigned char lockedTouchX = gTouchInfo[currentPlayerSlot].x;
            mModel.mTouchLocked = 1;
            mModel.mTouchX = lockedTouchX;
            mModel.mTouchY = lockedTouchY;
        }
        Sound::PlayBank2_2D(NCS_SE_MGS_SITAHIT);
        return;
    }
}

void dScMgCup_c::StateWaitForInput() {
    mTimer -= 1;
    if (mTimer > 0)
        return;
    Mg_ShowBanner(MG_BANNER_WHERE, CUP_BANNER_X, CUP_WHERE_BANNER_Y, 0, -1, MG_BANNER_STYLE_AUTO);
    mState = CUP_SELECT;
}

void dScMgCup_c::StateShuffle() {
    int oldX, oldY;

    {
        int absoluteSpeed = mShuffleSpeed;
        int volume;
        if (absoluteSpeed < 0)
            absoluteSpeed = -absoluteSpeed;
        volume = (absoluteSpeed * FX32_CONST(0.1220703125)) / FX32_CONST(1);
        if (volume >= CUP_SHUFFLE_VOLUME_MAX)
            volume = CUP_SHUFFLE_VOLUME_MAX;
        mShuffleSound = Sound_KeepLoopingWithTrackParams(mShuffleSound, NCS_SEQARC_SYSTEM, NCS_SE_MGS_HIKIZUR, 2 /* track of the dragging loop */, 0, volume, 0, 0);
    }

    mShuffleAngle += mShuffleSpeed;

    {
        s16 speed = mShuffleSpeed;
        if ((speed >= 0 && mShuffleAngle >= DEG(180)) || (speed < 0 && mShuffleAngle <= DEG(180))) {
            mShuffleAngle = DEG(180);
        }
    }

    {
        int slot = mCupAtSlot[mSwapSlotA];
        int cosine = FX_CosIdx(mShuffleAngle >> 4);
        oldX = mCup[slot].x;
        oldY = mCup[slot].y;
        mCup[slot].x = mMid.x - FX_MUL(cosine, mHalfX);
    }
    {
        int slot = mCupAtSlot[mSwapSlotA];
        mCup[slot].y = mMid.y - FX_MUL(FX_SinIdx(mShuffleAngle >> 4), CUP_SHUFFLE_LIFT);
    }
    {
        int slot = mCupAtSlot[mSwapSlotA];
        mCupScale[slot] = ((mCup[slot].y - mMid.y) >> 7) + FX32_ONE;
    }
    {
        int slot = mCupAtSlot[mSwapSlotA];
        CupFx_MoveForCup(mFx, (u8)(s8)slot, mCup[slot].x - oldX, mCup[slot].y - oldY);
    }

    {
        int slot = mCupAtSlot[mSwapSlotB];
        int cosine = FX_CosIdx(mShuffleAngle >> 4);
        oldX = mCup[slot].x;
        oldY = mCup[slot].y;
        mCup[slot].x = mMid.x + FX_MUL(cosine, mHalfX);
    }
    {
        int slot = mCupAtSlot[mSwapSlotB];
        mCup[slot].y = mMid.y + FX_MUL(FX_SinIdx(mShuffleAngle >> 4), CUP_SHUFFLE_LIFT);
    }
    {
        int slot = mCupAtSlot[mSwapSlotB];
        mCupScale[slot] = ((mCup[slot].y - mMid.y) >> 7) + FX32_ONE;
    }
    {
        int slot = mCupAtSlot[mSwapSlotB];
        CupFx_MoveForCup(mFx, (u8)(s8)slot, mCup[slot].x - oldX, mCup[slot].y - oldY);
    }

    {
        u16 angle = mShuffleAngle;
        if (angle == DEG(180)) {
            int cupB = mCupAtSlot[mSwapSlotB];
            int cupA = mCupAtSlot[mSwapSlotA];
            mCupAtSlot[mSwapSlotA] = cupB;
            mCupAtSlot[mSwapSlotB] = cupA;
            mSwapsRemaining -= 1;
            if (mSwapsRemaining == 0) {
                mTimer = CUP_DELAY_HALF_S;
                mState = CUP_WAIT_FOR_INPUT;
            } else {
                u32 delayRoll = RandomIntInternal(&gActorRng.value);
                mTimer = (delayRoll >> 8) % CUP_SWAP_GAP_RANGE + 1; /* 1..24 frames between swaps */
                mState = CUP_PREPARE_SHUFFLE;
            }
        } else if (mFakeOut != 0) {
            s16 speed = mShuffleSpeed;
            if ((speed >= 0 && angle >= DEG(120)) || (speed < 0 && angle <= DEG(240))) {
                /* Keep the angle bump as a full assignment: += changes
                   the address calculation in this path. */
                speed = -speed;
                mShuffleSpeed = speed;
                mShuffleAngle = mShuffleAngle + DEG(180);
                {
                    int cupB = mCupAtSlot[mSwapSlotB];
                    int cupA = mCupAtSlot[mSwapSlotA];
                    mCupAtSlot[mSwapSlotA] = cupB;
                    mCupAtSlot[mSwapSlotB] = cupA;
                }
                mFakeOut = 0;
            }
        }
    }

    if (mSparkleShuffles != 0) {
        int effectTick = mTimer;
        if ((effectTick & 3) == 0) { /* a sparkle every 4 ticks, the offset advancing each time */
            int effectOffsetIndex;
            {
                int slot = mCupAtSlot[mSwapSlotA];
                effectOffsetIndex = (effectTick >> 2) & (CUP_NUM_SHUFFLE_OFFSETS - 1);
                CupFx_Spawn(mFx, CUPFX_KIND_SPARKLE, mCup[slot].x + (sCupShuffleOffsets[effectOffsetIndex].x << 12),
                            mCup[slot].y + (sCupShuffleOffsets[effectOffsetIndex].y << 12), slot);
            }
            {
                int slot = mCupAtSlot[mSwapSlotB];
                CupFx_Spawn(mFx, CUPFX_KIND_SPARKLE, mCup[slot].x + (sCupShuffleOffsets[effectOffsetIndex].x << 12),
                            mCup[slot].y + (sCupShuffleOffsets[effectOffsetIndex].y << 12), slot);
            }
        }
    } else {
        int effectTick = mTimer;
        if (effectTick & 1) {
            int effectOffsetIndex;
            {
                int slot = mCupAtSlot[mSwapSlotA];
                effectOffsetIndex = (effectTick >> 1) & (CUP_NUM_SHUFFLE_OFFSETS - 1);
                CupFx_Spawn(mFx, 1, mCup[slot].x + (sCupShuffleOffsets[effectOffsetIndex].x << 12),
                            mCup[slot].y + (sCupShuffleOffsets[effectOffsetIndex].y << 12), slot);
            }
            {
                int slot = mCupAtSlot[mSwapSlotB];
                CupFx_Spawn(mFx, 1, mCup[slot].x + (sCupShuffleOffsets[effectOffsetIndex].x << 12),
                            mCup[slot].y + (sCupShuffleOffsets[effectOffsetIndex].y << 12), slot);
            }
        }
        if ((mTimer & 3) == 0) { /* every 4th tick */
            {
                int slot = mCupAtSlot[mSwapSlotA];
                CupFx_Spawn(mFx, 0, mCup[slot].x - FX32_CONST(14), mCup[slot].y + FX32_CONST(28), slot);
            }
            {
                int slot = mCupAtSlot[mSwapSlotB];
                CupFx_Spawn(mFx, 0, mCup[slot].x - FX32_CONST(14), mCup[slot].y + FX32_CONST(28), slot);
            }
        }
    }

    mTimer += 1;
}

void dScMgCup_c::StatePrepareShuffle() {
    mTimer--;
    if (mTimer > 0)
        return;
    SetupSwap();
    if (mSparkleShuffles != 0)
        mSparkleShuffles--;
    mState = CUP_SHUFFLE;
}

void dScMgCup_c::StateSetup() {
    int cupIndex;
    int score;
    unsigned int rnd;
    unsigned int randomUpper;
    unsigned int roundRow;
    unsigned int fakeOutSwap;

    mTimer--;
    if (mTimer > 0) {
        return;
    }

    for (cupIndex = 0; cupIndex < CUP_NUM_CUPS; cupIndex++) {
        mRevealRequested[cupIndex] = 0;
        UpdateAnim(cupIndex);
    }

    score = mHudScore;
    if (score < CUP_MAX_SCRIPTED_SCORE) {
        mRoundRow = (unsigned char)score;
    } else {
        rnd = RandomIntInternal(&gActorRng.value);
        randomUpper = rnd >> 16;
        roundRow = (randomUpper % CUP_RANDOM_ROWS) + CUP_RANDOM_ROW_BASE;
        mRoundRow = (unsigned char)roundRow;
    }

    mSwapsRemaining = sCupRoundTable[mRoundRow].swaps;

    if (score > CUP_TWO_CONTENT_SCORE) {
        rnd = RandomIntInternal(&gActorRng.value);
        if (rnd & 1) {
            mTargetContent = 1;
        } else {
            mTargetContent = CUP_CONTENT_SECOND;
        }
    } else if (score == CUP_TWO_CONTENT_SCORE) {
        mTargetContent = CUP_CONTENT_SECOND;
    }

    mSparkleShuffles = 0;
    mCorrect = 0;
    mState = CUP_PREPARE_SHUFFLE;
    mTimer = CUP_DELAY_HALF_S;
    mRevealCup = CUP_NO_REVEAL;
    mShuffleSound = 0;
    FreeGfxSlotsById(MG_BANNER_NONE);

    rnd = RandomIntInternal(&gActorRng.value);
    fakeOutSwap = (rnd % 10) + 1; /* which of the first 10 swaps is the fake-out */
    mFakeOutAt = (unsigned char)fakeOutSwap;

    if (mPromptBlinkCount == 0) {
        mPromptEnabled = 1;
        mPromptBlinkCount = 1;
        mPromptBlinkTimer = 0;
    }
}

/* Slot 20: the win animation on mModel. */
void dScMgCup_c::OnNewRecord() {
    mModel.PlayCheer();
}

void dScMgCup_c::StartRound(int msg) {
    int i;

    if (msg == MG_STATE_RETRY_PROMPT || msg == MG_STATE_GAME_OVER) {
        if (msg == MG_STATE_RETRY_PROMPT) {
            mHudScore = 0;
        } else {
            mHudScore = 0;
            Mg_SubmitScore(mHudScore);
        }
        mCredits = CUP_START_STOCK;
        mCreditsShown = mCredits;
        mCupContents[0] = 1;
        mCupContents[1] = 0;
        if (mHudScore >= CUP_TWO_CONTENT_SCORE) {
            mCupContents[2] = CUP_CONTENT_SECOND;
        } else {
            mCupContents[2] = 0;
        }
        mTargetContent = 1;
    } else if (msg == MG_STATE_ROUND_CLEAR) {
        mCredits = CUP_START_STOCK;
        mCreditsShown = mCredits;
        if (mHudScore == CUP_TWO_CONTENT_SCORE) {
            mCupContents[0] = 1;
            mCupContents[1] = 0;
            mCupContents[2] = CUP_CONTENT_SECOND;
        }
    }

    for (i = 0; i < CUP_NUM_CUPS; i++) {
        if (mCupContents[i] != 0) {
            mAnim[i] = CUP_ANIM_SHOW_FILLED;
        } else {
            mAnim[i] = 0;
        }
        mFrame[i] = 0;
        mTick[i] = 0;
    }

    mTimer = CUP_DELAY_1S;
    mState = CUP_SETUP;
    mModel.mTouchLocked = 0;
    mModel.ResetPose();

    mLevel = mHudScore;
    if (mLevel > FX32_CONST(2.4409179688)) {
        mLevel = FX32_CONST(2.4409179688);
    }
    Mg_ShowBanner(MG_BANNER_LEVEL, CUP_BANNER_X, CUP_LEVEL_BANNER_Y, 1, -1, MG_BANNER_STYLE_AUTO);
}

/* Slot 9: submits cups in descending screen-y order. The animation frame
 * index follows draw order, while position/content follow the cup index. */
s32 dScMgCup_c::Render() {
    int order[3];
    int initialSlot;
    int limit;
    int sortIndex;
    int currentCup;
    int nextCup;
    int drawIndex;
    int cup;

    for (initialSlot = 0; initialSlot < CUP_NUM_CUPS; initialSlot++) {
        order[initialSlot] = initialSlot;
    }

    for (limit = CUP_NUM_CUPS; limit > 1; limit--) {
        for (sortIndex = 0; sortIndex < limit - 1; sortIndex++) {
            nextCup = order[sortIndex + 1];
            currentCup = order[sortIndex];
            if (mCup[currentCup].y < mCup[nextCup].y) {
                order[sortIndex] = nextCup;
                order[sortIndex + 1] = currentCup;
            }
        }
    }

    for (drawIndex = 0; drawIndex < CUP_NUM_CUPS; drawIndex++) {
        cup = order[drawIndex];
        CupFx_DrawForCup(mFx, (char)cup);
        DrawOamList(sCupAnimTable[mAnim[cup]][mFrame[drawIndex]].list, mCup[cup].x, mCup[cup].y,
                    mCupScale[cup], mCupContents[cup]);
    }

    if (mState == CUP_SELECT || mState == CUP_RESULT) {
        Hud_RenderSprite(sCupSelectHudSprite, CUP_HINT_X, CUP_HINT_Y, (mTargetContent == CUP_CONTENT_SECOND) ? CUP_HINT_SECOND_FRAME : -1, -1);
    }

    Mg_DrawStockCounter(mCredits, 1);
    DrawScoreTally(CUP_TALLY_X, CUP_TALLY_Y, 1);
    mModel.Draw();
    return 1;
}

/* Slot 6: runs the current state, then advances each cup's animation
   according to the duration stored in its current frame. */
s32 dScMgCup_c::Behavior() {
    int cupIndex;
    (this->*sCupStateTable[mState])();
    for (cupIndex = 0; cupIndex < CUP_NUM_CUPS; cupIndex++) {
        AnimStep *frame = &sCupAnimTable[mAnim[cupIndex]][mFrame[cupIndex]];
        int frameDuration = frame->ticks;
        if (frameDuration != 0) {
            mTick[cupIndex] += 1;
            if (mTick[cupIndex] >= frameDuration) {
                mTick[cupIndex] = 0;
                mFrame[cupIndex] += 1;
                PlayAnimSound(mAnim[cupIndex], mFrame[cupIndex], cupIndex);
            }
        }
    }
    CupFx_UpdateAll(mFx);
    mModel.Update();
    return 1;
}

/* Slot 0: sets up the sub-screen backgrounds, loads the board graphics,
   places the three cups and starts a game through StartRound(MG_STATE_RETRY_PROMPT). */
s32 dScMgCup_c::InitResources() {
    void *file;

    gMainScreenLayers = DISPLAY_LAYER_BG0 | DISPLAY_LAYER_OBJ;
    Camera_InitPresenterView(&mCamera);
    if (mModel.Load() == 0)
        return 0;

    G2S_SetBG0Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x1000,
                      GX_BG_CHARBASE_0x14000, GX_BG_EXTPLTT_23);
    G2S_BG0Mosaic(false);
    G2S_SetBG0Priority(0);
    SetSubBg0Offset(0, 0);

    gSubScreenLayers |= DISPLAY_LAYER_BG0;
    G2S_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x2000,
                          GX_BG_CHARBASE_0x14000);
    G2S_BG2Mosaic(false);
    G2S_SetBG2Priority(CUP_BG2_PRIORITY);
    SetSubBg2Offset(0, 0);

    gSubScreenLayers |= DISPLAY_LAYER_BG2;

    LoadCompressedFileAt(ASSET_D_2D_MG_BG_CUP_NCG_BIN, (char *)G2S_GetBG2CharPtr() + CUP_BG_CHAR_OFFSET);
    file = LoadFile(ASSET_D_2D_MG_BG_CUP_NCL_BIN);
    GXS_LoadBGPltt(file, CUP_BG_PLTT_OFFSET, CUP_BG_PLTT_BYTES);
    Deallocate(file);
    LoadCompressedFileAt(ASSET_D_2D_MG_BG_CUP2_2_NSC_BIN, G2S_GetBG0ScrPtr());
    LoadCompressedFileAt(ASSET_D_2D_MG_BG_CUP2_1_NSC_BIN, G2S_GetBG2ScrPtr());
    LoadCompressedFileAt(ASSET_D_2D_MG_CUP_NCG_BIN, G2S_GetOBJCharPtr());
    file = LoadFile(ASSET_D_2D_MG_CUP_NCL_BIN);
    GXS_LoadOBJPltt(file, 0, CUP_OBJ_PLTT_BYTES);
    Deallocate(file);

    gFrameStep = 1;
    Mg_ResetRecordBannerPos();
    sMgClearBannerX = CUP_BANNER_X;
    sMgClearBannerY = 0x88; /* y of the clear banner, px */
    sMgPlayAgainX = 0x40; /* retry button, px */
    sMgPlayAgainY = CUP_BUTTON_ROW_Y;
    sMgQuitX = 0xc0; /* quit button, px */
    sMgQuitY = CUP_BUTTON_ROW_Y;

    {
        int i;
        for (i = 0; i < CUP_NUM_CUPS; i++) {
            mCup[i].x = sCupHomePositions[i].x;
            mCup[i].y = sCupHomePositions[i].y;
            mCupScale[i] = FX32_CONST(1.0);
            mCupAtSlot[i] = i;
            mRevealRequested[i] = 1;
        }
    }

    StartRound(MG_STATE_RETRY_PROMPT);
    CupFx_ClearAll(mFx);
    return 1;
}
/* The constructor is inline, so the factory below holds it. The body is
   empty: the base constructors, mParticle, mModel and the two arrays
   (through __cxa_vec_ctor) are all the compiler's. */
inline dScMgCup_c::dScMgCup_c() {}

void *dScMgCup_c_classInit() {
    return new dScMgCup_c;
}

/* The effect slot's constructor, which __cxa_vec_ctor runs on each of mFx.
   Empty, like its destructor. */
CupFx::CupFx() {}

/* Static-init globals (was the handwritten __sinit_ov006_021303d0 shard).
 * The compiler materializes and copies eight native member-pointer constants;
 * Behavior indexes this table by mState. Definition order is the retail
 * initializer's copy order. */
PMF sCupStateTable[8] = {
    &dScMgCup_c::StateSetup,        &dScMgCup_c::StatePrepareShuffle, &dScMgCup_c::StateShuffle,
    &dScMgCup_c::StateWaitForInput, &dScMgCup_c::StateSelect,         &dScMgCup_c::StateResult,
    &dScMgCup_c::StateFinish,       &dScMgCup_c::StateIdle,
};

extern "C" {
/* One sprite list per animation frame, in ROM address order; each run ends
 * at the entry whose attr3 is 0xffff. */
OamAttr sCupFrameSprite0[2] = {
    {0x00c6, 0xc1d9, 0x0500, 0x0000},
    {0x00e9, 0x8000, 0x251c, 0xffff},
};
OamAttr sCupFrameSprite1[2] = {
    {0x00dc, 0xc1d4, 0x0400, 0x0000},
    {0x00fe, 0x81f7, 0x251c, 0xffff},
};
OamAttr sCupFrameSprite2[2] = {
    {0x00cc, 0xc1d1, 0x0410, 0x0000},
    {0x00ef, 0x81fe, 0x251c, 0xffff},
};
OamAttr sCupFrameSprite3[4] = {
    {0x4002, 0x41dd, 0x35dc, 0x0000},
    {0x40f2, 0x81df, 0x359c, 0x0000},
    {0x00cc, 0xc1d1, 0x0410, 0x0000},
    {0x00ef, 0x81fe, 0x251c, 0xffff},
};
OamAttr sCupFrameSprite4[4] = {
    {0x00f0, 0x81e0, 0x3598, 0x0000},
    {0x00e6, 0x41e8, 0x3536, 0x0000},
    {0x00c6, 0xc1d9, 0x0500, 0x0000},
    {0x00e9, 0x8000, 0x251c, 0xffff},
};
OamAttr sCupFrameSprite5[5] = {
    {0x00d4, 0x81e3, 0x0510, 0x0000}, {0x80d4, 0x8003, 0x0514, 0x0000},
    {0x40f4, 0x81e3, 0x0590, 0x0000}, {0x00f4, 0x4003, 0x0594, 0x0000},
    {0x00ea, 0x8000, 0x251c, 0xffff},
};
OamAttr sCupFrameSprite6[8] = {
    {0x00e8, 0x41e5, 0x35b6, 0x0000}, {0x40f8, 0x41dd, 0x35fc, 0x0000},
    {0x4000, 0x81e1, 0x35d8, 0x0000}, {0x00d4, 0x81e3, 0x0510, 0x0000},
    {0x80d4, 0x8003, 0x0514, 0x0000}, {0x40f4, 0x81e3, 0x0590, 0x0000},
    {0x00f4, 0x4003, 0x0594, 0x0000}, {0x00ea, 0x8000, 0x251c, 0xffff},
};
OamAttr sCupFrameSprite7[9] = {
    {0x00fb, 0x41e5, 0x35d0, 0x0000}, {0x00e4, 0x81de, 0x3488, 0x0000},
    {0x00d4, 0x81e3, 0x0510, 0x0000}, {0x80d4, 0x8003, 0x0514, 0x0000},
    {0x40f4, 0x81e3, 0x0590, 0x0000}, {0x00f4, 0x4003, 0x0594, 0x0000},
    {0x00ea, 0x8000, 0x251c, 0x0000}, {0x40fc, 0x41e7, 0x2518, 0x0000},
    {0x4004, 0x41e3, 0x24fc, 0xffff},
};
OamAttr sCupFrameSprite8[9] = {
    {0x40f5, 0x81dd, 0x3558, 0x0000}, {0x00dc, 0x81dd, 0x3488, 0x0000},
    {0x00d4, 0x81e3, 0x0510, 0x0000}, {0x80d4, 0x8003, 0x0514, 0x0000},
    {0x40f4, 0x81e3, 0x0590, 0x0000}, {0x00f4, 0x4003, 0x0594, 0x0000},
    {0x00ea, 0x8000, 0x251c, 0x0000}, {0x40f9, 0x41e9, 0x2518, 0x0000},
    {0x4001, 0x41e5, 0x24fc, 0xffff},
};
OamAttr sCupFrameSprite9[9] = {
    {0x40ef, 0x81de, 0x348c, 0x0000}, {0x00d7, 0x81dd, 0x3488, 0x0000},
    {0x00d4, 0x81e3, 0x0510, 0x0000}, {0x80d4, 0x8003, 0x0514, 0x0000},
    {0x40f4, 0x81e3, 0x0590, 0x0000}, {0x00f4, 0x4003, 0x0594, 0x0000},
    {0x00ea, 0x8000, 0x251c, 0x0000}, {0x40f9, 0x41e8, 0x2518, 0x0000},
    {0x4001, 0x41e2, 0x2538, 0xffff},
};
OamAttr sCupFrameSprite10[9] = {
    {0x40ed, 0x81dc, 0x34cc, 0x0000}, {0x00d3, 0x81dd, 0x3488, 0x0000},
    {0x00d4, 0x81e3, 0x0510, 0x0000}, {0x80d4, 0x8003, 0x0514, 0x0000},
    {0x40f4, 0x81e3, 0x0590, 0x0000}, {0x00f4, 0x4003, 0x0594, 0x0000},
    {0x00ea, 0x8000, 0x251c, 0x0000}, {0x40f9, 0x41e6, 0x2518, 0x0000},
    {0x4001, 0x41e0, 0x2538, 0xffff},
};
OamAttr sCupFrameSprite11[10] = {
    {0x00cc, 0x81df, 0x0508, 0x0000}, {0x80cc, 0x81ff, 0x050c, 0x0000},
    {0x80cc, 0x400f, 0x050e, 0x0000}, {0x40ec, 0x81df, 0x0588, 0x0000},
    {0x00ec, 0x41ff, 0x058c, 0x0000}, {0x80ec, 0x000f, 0x058e, 0x0000},
    {0x40fc, 0x41df, 0x05c8, 0x0000}, {0x40fc, 0x01ff, 0x05cc, 0x0000},
    {0x00fc, 0x000f, 0x05ce, 0x0000}, {0x00ea, 0x8001, 0x251c, 0xffff},
};
OamAttr sCupFrameSprite12[12] = {
    {0x00f0, 0x81e0, 0x3598, 0x0000}, {0x00e6, 0x41e6, 0x3576, 0x0000},
    {0x00cc, 0x81df, 0x0508, 0x0000}, {0x80cc, 0x81ff, 0x050c, 0x0000},
    {0x80cc, 0x400f, 0x050e, 0x0000}, {0x40ec, 0x81df, 0x0588, 0x0000},
    {0x00ec, 0x41ff, 0x058c, 0x0000}, {0x80ec, 0x000f, 0x058e, 0x0000},
    {0x40fc, 0x41df, 0x05c8, 0x0000}, {0x40fc, 0x01ff, 0x05cc, 0x0000},
    {0x00fc, 0x000f, 0x05ce, 0x0000}, {0x00ea, 0x8001, 0x251c, 0xffff},
};
AnimStep sCupAnim0[] = {{sCupFrameSprite5, 0}};
AnimStep sCupAnim1[] = {
    {sCupFrameSprite5, 1}, {sCupFrameSprite11, 3}, {sCupFrameSprite0, 3},
    {sCupFrameSprite2, 3}, {sCupFrameSprite1, 0},
};
AnimStep sCupAnim2[] = {
    {sCupFrameSprite1, 1}, {sCupFrameSprite2, 3}, {sCupFrameSprite0, 3},
    {sCupFrameSprite11, 3}, {sCupFrameSprite5, 0},
};
AnimStep sCupAnim3[] = {{sCupFrameSprite6, 0}};
AnimStep sCupAnim4[] = {
    {sCupFrameSprite6, 1}, {sCupFrameSprite12, 3}, {sCupFrameSprite4, 3},
    {sCupFrameSprite3, 3}, {sCupFrameSprite1, 0},
};
AnimStep sCupAnim5[] = {
    {sCupFrameSprite1, 1},
    {sCupFrameSprite3, 3},
};
AnimStep sCupAnim6[] = {
    {sCupFrameSprite1, 1}, {sCupFrameSprite3, 3},  {sCupFrameSprite4, 3},
    {sCupFrameSprite12, 3}, {sCupFrameSprite7, 45}, {sCupFrameSprite8, 3},
    {sCupFrameSprite9, 3}, {sCupFrameSprite10, 3},  {sCupFrameSprite9, 3},
    {sCupFrameSprite8, 3}, {sCupFrameSprite7, 7},  {sCupFrameSprite8, 3},
    {sCupFrameSprite9, 3}, {sCupFrameSprite10, 3},  {sCupFrameSprite9, 3},
    {sCupFrameSprite8, 3}, {sCupFrameSprite7, 0},
};
}

RoundRow sCupRoundTable[10] = {
    {8, 1, 0},  {10, 4, 3}, {12, 7, 6}, {8, 1, 0},  {10, 2, 1},
    {12, 4, 3}, {14, 6, 5}, {10, 2, 1}, {12, 4, 3}, {16, 7, 6},
};

RestPos sCupHomePositions[3] = {
    {60 << 12, 112 << 12},
    {140 << 12, 112 << 12},
    {220 << 12, 112 << 12},
};

IdxPair sCupSwapFirst[3] = {{0, 1}, {1, 2}, {0, 2}};

AnimStep *sCupAnimTable[7] = {
    sCupAnim0, sCupAnim1, sCupAnim2, sCupAnim3,
    sCupAnim4, sCupAnim5, sCupAnim6,
};

/* Single-sprite effect templates in sCupFxSprites index order. */
OamAttr sCupFxTemplate0 = {0x00f8, 0x41f8, 0x15d2, 0xffff};
OamAttr sCupFxTemplate1 = {0x00f8, 0x41f8, 0x15d4, 0xffff};
OamAttr sCupFxTemplate2 = {0x00fc, 0x01fc, 0x15f6, 0xffff};
OamAttr sCupFxTemplate3 = {0x00fc, 0x01fc, 0x15f7, 0xffff};
OamAttr *sCupFxSprites[4] = {&sCupFxTemplate0, &sCupFxTemplate1, &sCupFxTemplate2,
                             &sCupFxTemplate3};
/* Retail places this byte table on a four-byte boundary. */
u8 sCupFxFrameSprites[14] = {3, 2, 1, 0, 1, 2, 0, 0, 0, 0, 0, 0, 1, 2};
/* Eight signed pixel offsets used by the shuffle sparkle effects. */
CupShuffleOffset sCupShuffleOffsets[CUP_NUM_SHUFFLE_OFFSETS] = {{-40, 16}, {0, 24},   {15, 9},  {-30, 18},
                                          {5, 19},   {-20, 20}, {10, 14}, {-10, 22}};
s16 sCupShuffleSpeeds[16] = {512,  -512,  1024, -1024, 1536, -1536, 2048, -2048,
                             2560, -2560, 3072, -3072, 3584, -3584, 4096, -4096};
int sCupFxScales[14] = {6144, 4096, 4096, 3584, 4096, 4096, 4096,
                        2048, 2048, 2560, 3072, 3584, 4096, 4096};
extern "C" {
BaseSpawnInfo<void> g_profile_MG_CUP = {dScMgCup_c_classInit, 361, 361};
}
