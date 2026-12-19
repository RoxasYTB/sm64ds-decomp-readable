//cpp
/* Memory Master (MG_MEMORY_J). Deal the cards, move the markers, judge pairs.
 *
 * Functions are in ROM order; do not reorder. The local pragmas keep their
 * emission. Earlier probes are in
 * notes/experiments/pr2875-source-repair-0920.json.
 *
 * leftovers:
 * - DrawCards steps a char* by 0x18 from this. mCards[i] and a card
 *   pointer both change that loop.
 * - CheckFinished's clear-bonus call reads mCredits through WordAt, as
 *   dScMgMemory_c's twin does; the plain read changes four words.
 *   mUnusedCount is only cleared.
 * - Camera_InitDealerView sets mCamera and tail-calls
 *   Camera_UpdateMatrices. Render and InitResources call that wrapper.
 * - Mg_SaveRecordPair stays the linker name. Its body is not in this
 *   file.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum dScMgMemory2_c_AssetId { ASSET_D_2D_MG_CARD_NCL_BIN = 0x00bb };

#define MEMORY2_PLAYER_REST_X     12  /* a player's rest x is 12 + 16 * player (pixels) */
#define MEMORY2_PLAYER_REST_STEP  16
#define MEMORY2_PLAYER_REST_Y     44  /* the rest y is -44 */
#define MEMORY2_ARRIVE_RADIUS     3   /* a player this close to its rest spot stops */
#define MEMORY2_CARD_ARRIVE_RADIUS 6  /* same for a flying card */
#define MEMORY2_CARD_TOUCH_HALF_W 0x10
#define MEMORY2_CARD_TOUCH_HALF_H 0x16
#define MEMORY2_MAX_MISSES        5
#define MEMORY2_COINS_PER_LIFE    5   /* payout per miss left */
#define MEMORY2_FLIP_ALL_FRAMES   32
#define MEMORY2_NO_CARD           0xff
#define MEMORY2_NUM_PREVIEW_CARDS 8
#define MEMORY2_MESSAGE_X         0xe0 /* x, y of the score tally drawn as the on-screen message */
#define MEMORY2_MESSAGE_Y         0x14
#define MEMORY2_CURSOR_X          0xe0 /* x, y of the blinking cursor sprite */
#define MEMORY2_CURSOR_Y          0xa0
#define MEMORY2_CREDITS_X         0xc
#define MEMORY2_CREDITS_Y         0xc
#define MEMORY2_CURSOR_BLINK_FRAMES 20 /* frames per blink phase */
#define MEMORY2_RESULT_WAIT_FRAMES  64
#define MEMORY2_CARD_DELAY_FRAMES   16
#define MEMORY2_DIFFICULTY_EASY       0 /* mDifficulty: set from mHudScore in SetupDifficulty (1 is the medium layout) */
#define MEMORY2_DIFFICULTY_HARD       2
#define MEMORY2_FLIP_TIME_MASK        0xff /* the flip frame-time table holds bytes in u16 slots */
#define MEMORY2_PAIR_SIZE         2   /* equal cards that make a pair */
#define MEMORY2_FLIP_FRAMES       5   /* flip animation frames per card value in sMemory2CardFrameSprites */
#define MEMORY2_LAST_FLIP_FRAME   4
#define MEMORY2_CARD_W            0x18 /* card sprite width, px */
#define MEMORY2_FLY_CATCHUP_PX    4   /* a flying card this close to the previous one pushes it off too */
#define MEMORY2_PREVIEW_STEP_FRAMES 20 /* preview time: 80 frames plus 20 per difficulty level */
#define MEMORY2_PREVIEW_BASE_FRAMES 80
#define MEMORY2_DEAL_SIGNALS_NORMAL 2 /* deal signals the dealer must raise before each card is placed */
#define MEMORY2_DEAL_SIGNALS_HARD   3
#define MEMORY2_DEAL_SIGNALS_FOURTH 4
#define MEMORY2_SHUFFLE_ROUNDS    4
#define MEMORY2_PAIRS_EASY        8   /* mTargetPairs per difficulty (also the number of card values in play) */
#define MEMORY2_PAIRS_MEDIUM      9
#define MEMORY2_PAIRS_HARD        10
#define MEMORY2_MEDIUM_SCORE      5   /* mHudScore needed for difficulty 1 */
#define MEMORY2_HARD_SCORE        10  /* mHudScore needed for difficulty 2 */
#define MEMORY2_NUM_PLAYERS       3
#define MEMORY2_OBJ_PLTT_BYTES    0x100
#define MEMORY2_TOP_SCREEN_Y_OFFSET 0x20

#include "dScMgMemory2_c.h"
#include "nitro/hw/registers.h"
#include "SpawnInfo.h"
#include "Sound.h"
#include "types.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "common.h"
#include "decl_common.h"
#include "LevelRng.h"
#include "math/CalcLib.h"
#include "PlayerInput.h"
#include "nitro/gx/gx_load.h"
#include "nitro/gx/gx_bgcnt.h"
#include "sound_data.h"
#include "mg_limits.h"
#include "mg_banner_ids.h"

/* Indices into sMemory2StateTable, named after the state each row runs. */
#define MEMORY2_SETUP  0
#define MEMORY2_PLAY   1
#define MEMORY2_JUDGE  2
#define MEMORY2_RESULT 3
#define MEMORY2_EXIT   4


namespace cstd {
s16 atan2(s32, s32);
}

typedef void (dScMgMemory2_c::*dScMgMemory2_cState)();
typedef void (dScMgMemory2_c::*dScMgMemory2_cCardState)(int);
extern "C" dScMgMemory2_cCardState sMemory2CardTable[];

extern "C" dScMgMemory2_cState sMemory2ResultTable[];
extern "C" dScMgMemory2_cState sMemory2StateTable[];
extern "C" dScMgMemory2_cState sMemory2RoundTable[];

extern "C" {
extern void Hud_RenderSprite(OamAttr *a0, int a1, int a2, int a3, int a4);
/* The third difficulty's card resting positions: four rows of five x/y
 * screen pairs, bottom row first. sMemory2CardPositionsPerDifficulty[2]. */
u16 sMemory2CardPositionsDifficulty2[40] = {
    0x0040, 0x00a8, 0x0060, 0x00a8, 0x0080, 0x00a8, 0x00a0, 0x00a8, 0x00c0, 0x00a8,
    0x0040, 0x0078, 0x0060, 0x0078, 0x0080, 0x0078, 0x00a0, 0x0078, 0x00c0, 0x0078,
    0x0040, 0x0048, 0x0060, 0x0048, 0x0080, 0x0048, 0x00a0, 0x0048, 0x00c0, 0x0048,
    0x0040, 0x0018, 0x0060, 0x0018, 0x0080, 0x0018, 0x00a0, 0x0018, 0x00c0, 0x0018,
};
/* Sprite index per card value and flip frame (value * 5 + frame): values
 * 1..10 are {0, 1, 2, match frame, match frame}; value 0 and the last word
 * are zero. */
u16 sMemory2CardFrameSprites[56] = {
    0, 0, 0, 0,  0,  // card back
    0, 1, 2, 4,  3,  // value 1
    0, 1, 2, 6,  5,  // value 2
    0, 1, 2, 8,  7,  // value 3
    0, 1, 2, 10, 9,  // value 4
    0, 1, 2, 12, 11, // value 5
    0, 1, 2, 14, 13, // value 6
    0, 1, 2, 16, 15, // value 7
    0, 1, 2, 18, 17, // value 8
    0, 1, 2, 20, 19, // value 9
    0, 1, 2, 22, 21, // value 10
    0,               // unused
};
extern OamAttr *sMemory2CardSprites[];
extern const s32 sMemory2FlyAwayLimitPerMode[3] = {
    4,
    6,
    5,
};
extern u16 sMemory2CardPositionsDifficulty0[];
extern u16 sMemory2CardPositionsDifficulty1[];
u16 *sMemory2CardPositionsPerDifficulty[] = {sMemory2CardPositionsDifficulty0, sMemory2CardPositionsDifficulty1,
                                             sMemory2CardPositionsDifficulty2};
unsigned short sMemory2FlipFrameTimes[6] = {8, 6, 4, 6, 24, 24};
extern void Mg_SaveRecordPair(int a, int b);
extern const int sMemory2ResultRowsPerDifficulty[3] = {
    4,
    3,
    4,
};
extern const int sMemory2ResultColsPerDifficulty[3] = {
    4,
    6,
    5,
};
extern short gMgCoinsStatus;
extern void Mg_SetSharedState(int);
extern void Mg_SubmitScore(int self);
extern const int sMemory2FourthDealsPerDifficulty[3] = {
    16,
    18,
    20,
};
extern const int sMemory2HardDealsPerMode[3] = {
    12,
    18,
    15,
};
extern const int sMemory2NormalDealsPerDifficulty[3] = {
    8,
    12,
    10,
};
extern const int sMemory2EasyDealsPerDifficulty[3] = {
    4,
    6,
    5,
};
extern const int sMemory2PreviewCountPerDifficulty[3] = {
    4,
    6,
    8,
};
extern const int sMemory2PreviewTimePerDifficulty[3] = {
    16,
    18,
    20,
};
extern void FreeGfxSlotsById(int x);
s32 GetGameLanguage(void);
void *LoadFile(int handle);
void DecompressLZ16(void *src, void *dst);
void Deallocate(void *ptr);
int Mg_GetSavedRecord0(void);
int Mg_GetSavedRecord1(void);
void Mg_SetTopScreenYOffset(int v);
extern u8 gMainScreenLayers;
extern u8 gSubScreenLayers;
}
extern void MgCoins_StartLoseOneMore(void);
extern void MgCoins_StartPayout(int count);
extern void Mg_SetPerfectBanner(void);
extern void MgCoins_Reset(void);
extern void MgCoins_Update(void);
void LoadCard2SubBg3(void *);
void Mg_PlaceBannersOnTopScreen(void);

/* The scene seen through a pointer stepped one card at a time, for the
 * DrawCards walk. */
#define MEMORY2(p) ((dScMgMemory2_c *)(p))

#pragma defer_codegen off

/* Destroys mDealer, then the inherited scene. CodeWarrior emits both D1 and
 * D0 from this one definition. */
dScMgMemory2_c::~dScMgMemory2_c() {}
/* Deleting variant, emitted from the destructor above. */

void dScMgMemory2_c::DrawMessage() {
    if (mMessageVisible == 0)
        return;
    DrawScoreTally(MEMORY2_MESSAGE_X, MEMORY2_MESSAGE_Y, 1);
}

void dScMgMemory2_c::DrawCursor() {
    if (mCursor.enabled == 0)
        return;
    DrawBlinkSprite(MEMORY2_CURSOR_X, MEMORY2_CURSOR_Y);
}

void dScMgMemory2_c::UpdateCursor() {
    if (mCursor.visible == 0)
        return;
    {
        /* Kept (#821 r83): blinkTimer++, += 1 and `++blinkTimer < 20` on the
           member all lose the ROM's register-held timer address. */
        unsigned short *timer = &mCursor.blinkTimer;
        *timer = *timer + 1;
        if (*timer < MEMORY2_CURSOR_BLINK_FRAMES)
            return;
        *timer = 0;
    }
    mCursor.frame++;
    mCursor.frame &= 1;
}

void dScMgMemory2_c::ShowCursor() {
    mCursor.visible = 1;
    mCursor.enabled = 1;
    mCursor.x = FX32_CONST(236);
    mCursor.y = FX32_CONST(168);
    mCursor.blinkTimer = 0;
    mCursor.frame = 0;
}

void dScMgMemory2_c::HideCursor() {
    mCursor.visible = 0;
    mCursor.enabled = 0;
}

void dScMgMemory2_c::PlayerWait(int /* player */) {}

void dScMgMemory2_c::PlayerMove(int player) {
    int targetX = player * MEMORY2_PLAYER_REST_STEP + MEMORY2_PLAYER_REST_X;
    int dx, dy;

    dx = targetX - (mPlayers[player].x >> 12);
    dy = -MEMORY2_PLAYER_REST_Y - (mPlayers[player].y >> 12);

    mPlayers[player].angle = cstd::atan2(dy, dx);

    mPlayers[player].speed += FX32_CONST(0.125);

    {
        fx16 c = FX_CosIdx((u16)mPlayers[player].angle >> 4);
        mPlayers[player].x += FX_MUL(c, mPlayers[player].speed);
    }
    {
        fx16 s = FX_SinIdx((u16)mPlayers[player].angle >> 4);
        mPlayers[player].y += FX_MUL(s, mPlayers[player].speed);
    }

    dx = targetX - (mPlayers[player].x >> 12);
    dy = -MEMORY2_PLAYER_REST_Y - (mPlayers[player].y >> 12);

    if (dx < -MEMORY2_ARRIVE_RADIUS)
        return;
    if (dx > MEMORY2_ARRIVE_RADIUS)
        return;
    if (dy < -MEMORY2_ARRIVE_RADIUS)
        return;
    if (dy > MEMORY2_ARRIVE_RADIUS)
        return;

    mPlayers[player].x = targetX << 12;
    mPlayers[player].y = -FX32_CONST(44);
    mPlayers[player].state = PLAYER_WAIT;
}

void dScMgMemory2_c::PlayerDrop(int player) {
    if (mPlayers[player].delay != 0) {
        mPlayers[player].delay--;
        if ((s16)mPlayers[player].delay < 0)
            mPlayers[player].delay = 0;
        return;
    }
    mPlayers[player].x = FX32_CONST(12);
    mPlayers[player].y = FX32_CONST(12);
    mPlayers[player].dropped = 1;
    mPlayers[player].state = PLAYER_MOVE;
    mPlayers[player].speed = FX32_CONST(0.75);
}

void dScMgMemory2_c::InitPlayers() {
    int markerCount;
    int markerIndex;

    if (gMgScene != 0)
        markerCount = gMgScene->mCredits;
    else
        markerCount = 0;
    if (markerCount >= MEMORY2_MAX_MISSES)
        markerCount = MEMORY2_MAX_MISSES;

    /* Up to five markers, but mPlayers holds three (ResetGame clears three,
     * and mCursor follows at 0x53c4): markers 3 and 4 land past the array,
     * as they do in the ROM. */
    mMaxMisses = markerCount;
    for (markerIndex = 0; markerIndex < markerCount; markerIndex++) {
        mPlayers[markerIndex].active = 1;
        mPlayers[markerIndex].state = 0;
        mPlayers[markerIndex].delay = markerIndex * 16;
    }
}

/* WordAt stays for the clear bonus's mCredits read: as a plain member the
   multiply-add takes its registers the other way round (4 of 41 words),
   whichever side of the + mCredits sits on. mHudScore and the miss path's
   reads are plain. */
void Mg_SaveRecordPair(int r0arg, int r1arg);
inline int *WordAt(char *p) {
    return (int *)p;
}

void dScMgMemory2_c::CheckFinished() {
    if (mPairsFound >= mTargetPairs) {
        mResultTimer = MEMORY2_RESULT_WAIT_FRAMES;
        mState = STATE_RESULT;
        mSubstate = RESULT_WAIT;
        Mg_SaveRecordPair((MEMORY2_MAX_MISSES - mMisses) * MEMORY2_COINS_PER_LIFE + *WordAt((char *)&mCredits), mHudScore + 1);
    }
    if (mMisses >= mMaxMisses) {
        mResultTimer = MEMORY2_RESULT_WAIT_FRAMES;
        mState = STATE_RESULT;
        mSubstate = RESULT_WAIT;
        Mg_SaveRecordPair(mCredits, mHudScore - 1);
    }
}

void dScMgMemory2_c::JudgePair() {
    int first, second;
    unsigned char *firstState, *secondState;
    if (mSelectedCount < MEMORY2_PAIR_SIZE)
        return;
    first = mSelectedCards[0];
    firstState = &mCards[first].state;
    second = mSelectedCards[1];
    if (*firstState != CARD_WAIT)
        return;
    secondState = &mCards[second].state;
    if (*secondState != CARD_WAIT)
        return;
    if (mCards[first].value == mCards[second].value) {
        mCards[first].active = 0;
        mCards[first].visible = 0;
        mCards[second].active = 0;
        mCards[second].visible = 0;
        Sound_PlayBank2_2D(NCS_SE_SYS_CORRECT_CHIME);
        Sound::PlayBank2_2D(NCS_SE_MGM_L_PAIR);
        mPairsFound += 1;
        mSelectedCount = 0;
    } else {
        Sound_PlayBank2_2D(NCS_SE_SYS_BUZZER);
        Sound::PlayBank2_2D(NCS_SE_MGM_L_NOPAIR);
        mMisses += 1;
        MgCoins_StartLoseOneMore();
        if (mMisses < mMaxMisses) {
            *firstState = CARD_FLIP_DOWN;
            *secondState = CARD_FLIP_DOWN;
            mSelectedCount = 0;
        }
    }
}

// opt_propagation off keeps the card loop's constant live, as in the ROM.
/* Kept, measured (#821, 2026-11-16), the same as dScMgMemory_c::DrawCards,
 * its twin: the ROM copies the loop's zero into `dimmed` (mov r0, sb) and
 * computes it after the sprite index. Without the pragma this body is 27 of
 * 42 words off; mCards[cardIndex] in a for or do-while 27; `dimmed` passed
 * as `mState != STATE_JUDGE_PAIRS` or a ternary 26; the sprite index before
 * `dimmed` 29; a card pointer, local or walked, 36. */
#pragma push
#pragma opt_propagation off
void dScMgMemory2_c::DrawCards() {
    /* Kept (#821 r73): mCards[cardIndex] at every use is 0xac of 0xa8 (40
       words off) with the pragma, 0xa8 but 27 off without it. */
    char *raw = (char *)this;
    int cardIndex;
    int sprite, dimmed;
    char *p;

    /* p walks the 20 cards. sMemory2CardFrameSprites is indexed [value][frame].
     * mCards[cardIndex] in a for or do-while loop, with or without the
     * pragma, and a dMgMemory2Card_c pointer walk all change this function. */
    p = raw;
    cardIndex = 0;
    do {
        if (MEMORY2(p)->mCards[0].visible != 0) {
            dimmed = 0;
            if (mState != STATE_JUDGE_PAIRS)
                dimmed = 1;
            sprite = sMemory2CardFrameSprites[MEMORY2(p)->mCards[0].value * MEMORY2_FLIP_FRAMES +
                                              MEMORY2(p)->mCards[0].frame];
            Hud_RenderSprite(sMemory2CardSprites[sprite], MEMORY2(p)->mCards[0].x >> 12,
                             MEMORY2(p)->mCards[0].y >> 12, -1, dimmed);
        }
        cardIndex += 1;
        p += sizeof(dMgMemory2Card_c);
    } while (cardIndex < CARD_NUM);
}
#pragma pop

void dScMgMemory2_c::UpdateCards() {
    int cardIndex;
    for (cardIndex = 0; cardIndex < CARD_NUM; cardIndex++) {
        if (mCards[cardIndex].active)
            (this->*sMemory2CardTable[mCards[cardIndex].state])(cardIndex);
    }
}

void dScMgMemory2_c::CardFlyAway(int cardIndex) {
    s32 rowWidth;
    s32 column;
    s32 precedingOffset;
    s32 scanLimit;

    mCards[cardIndex].x -= FX32_CONST(16);
    if (mCards[cardIndex].flyAwayStarted == 0) {
        rowWidth = sMemory2FlyAwayLimitPerMode[mDifficulty];
        column = cardIndex;
        if (cardIndex >= rowWidth) {
            scanLimit = rowWidth;
            do {
                column -= scanLimit;
            } while (column >= scanLimit);
        }
        if (column == 0) {
            mCards[cardIndex].flyAwayStarted = 1;
            return;
        }
        scanLimit = column + 1;
        precedingOffset = 1;
        if (scanLimit > 1) {
            do {
                if (mCards[cardIndex - precedingOffset].active != 0) {
                    if (((mCards[cardIndex].x - mCards[cardIndex - precedingOffset].x) >> 12) <=
                        MEMORY2_FLY_CATCHUP_PX) {
                        mCards[cardIndex].flyAwayStarted = 1;
                        mCards[cardIndex - precedingOffset].state = CARD_FLY_AWAY;
                    }
                }
                precedingOffset++;
            } while (precedingOffset < scanLimit);
        }
    }
    if ((mCards[cardIndex].x >> 12) > -MEMORY2_CARD_W) {
        return;
    }
    mCards[cardIndex].active = 0;
    mCards[cardIndex].visible = 0;
}

void dScMgMemory2_c::CardFlipDown(int cardIndex) {
    unsigned short elapsed;
    mCards[cardIndex].animTimer += 1;
    elapsed = mCards[cardIndex].animTimer;
    if (elapsed < (sMemory2FlipFrameTimes[mCards[cardIndex].frame] & MEMORY2_FLIP_TIME_MASK))
        return;
    mCards[cardIndex].animTimer = 0;
    mCards[cardIndex].frame -= 1;
    if (mCards[cardIndex].frame == 0)
        mCards[cardIndex].state = CARD_SELECT;
}

void dScMgMemory2_c::CardWait(int /* card */) {}

void dScMgMemory2_c::CardFlipUp(int cardIndex) {
    unsigned short *timer = &mCards[cardIndex].animTimer;
    unsigned char *frame = &mCards[cardIndex].frame;
    *timer = *timer + 1;
    if (*timer < (sMemory2FlipFrameTimes[*frame] & MEMORY2_FLIP_TIME_MASK))
        return;
    *timer = 0;
    *frame = *frame + 1;
    if (*frame > MEMORY2_LAST_FLIP_FRAME) {
        *frame = MEMORY2_LAST_FLIP_FRAME;
        mCards[cardIndex].state = CARD_WAIT;
    }
}

void dScMgMemory2_c::CardSelect(int cardIndex) {
    unsigned int selectionIndex;
    unsigned int playerSlot;
    int touchPressed;
    int dx, dy;

    selectionIndex = mSelectedCount;
    if (selectionIndex >= MEMORY2_PAIR_SIZE)
        return;

    playerSlot = gActivePlayerSlot;
    touchPressed = 0;
    if (gTouchInfo[playerSlot].held != 0) {
        if (gTouchInfo[playerSlot].edge != 0) {
            touchPressed = 1;
        }
    }
    if (touchPressed == 0)
        return;

    dx = gTouchInfo[gActivePlayerSlot].x - (mCards[cardIndex].x >> 12);
    dy = gTouchInfo[gActivePlayerSlot].y - (mCards[cardIndex].y >> 12);

    if (dx < -MEMORY2_CARD_TOUCH_HALF_W)
        return;
    if (dx > MEMORY2_CARD_TOUCH_HALF_W)
        return;
    if (dy < -MEMORY2_CARD_TOUCH_HALF_H)
        return;
    if (dy > MEMORY2_CARD_TOUCH_HALF_H)
        return;

    mSelectedValues[selectionIndex] = mCards[cardIndex].value;
    mSelectedCards[mSelectedCount] = cardIndex;
    mSelectedCount++;
    mCards[cardIndex].state = CARD_FLIP_UP;
    PlayBank2AtScreenX(NCS_SE_MGM_C_TURN, mCards[cardIndex].x);

    if (mInputSeen != 0)
        return;
    mInputSeen++;
    Mg_SaveRecordPair(mCredits, mHudScore);
}

void dScMgMemory2_c::CardIdle(int /* card */) {}

void dScMgMemory2_c::CardMove(int cardIndex) {
    int coordinateIndex = cardIndex * 2;
    u16 *positions = sMemory2CardPositionsPerDifficulty[mDifficulty];
    int dx, dy, targetX, targetY;
    targetX = positions[coordinateIndex];
    dx = targetX - (mCards[cardIndex].x >> 12);
    targetY = positions[coordinateIndex + 1];
    dy = targetY - (mCards[cardIndex].y >> 12);

    mCards[cardIndex].angle = cstd::atan2(dy, dx);

    {
        s16 tv = FX_CosIdx((u16)mCards[cardIndex].angle >> 4);
        mCards[cardIndex].x += FX_MUL(tv, mCards[cardIndex].speed);
    }
    {
        s16 tv = FX_SinIdx((u16)mCards[cardIndex].angle >> 4);
        mCards[cardIndex].y += FX_MUL(tv, mCards[cardIndex].speed);
    }

    if (dx < -MEMORY2_CARD_ARRIVE_RADIUS)
        return;
    if (dx > MEMORY2_CARD_ARRIVE_RADIUS)
        return;
    if (dy < -MEMORY2_CARD_ARRIVE_RADIUS)
        return;
    if (dy > MEMORY2_CARD_ARRIVE_RADIUS)
        return;

    mCards[cardIndex].x = targetX << 12;
    mCards[cardIndex].y = targetY << 12;
    *&mCards[cardIndex].state = CARD_IDLE;
}

void dScMgMemory2_c::ResultFinish() {
    UpdateCards();
    UpdateCursor();

    if (mCardTimer != 0) {
        mCardTimer--;
        return;
    }

    int touchPressed = 0;
    int playerSlot = gActivePlayerSlot;
    if (gTouchInfo[playerSlot].held != 0) {
        if (gTouchInfo[playerSlot].edge != 0) {
            touchPressed = 1;
        }
    }
    if (touchPressed == 0) {
        return;
    }

    Sound_PlayBank2_2D(NCS_SE_SYS_TITLE_BUTTON);

    if (mCredits == 0) {
        for (int row = 0; row < sMemory2ResultRowsPerDifficulty[mDifficulty]; row++) {
            int lastActiveCard = MEMORY2_NO_CARD;
            for (int column = 0; column < sMemory2ResultColsPerDifficulty[mDifficulty]; column++) {
                if (mCards[row * sMemory2ResultColsPerDifficulty[mDifficulty] + column].active) {
                    lastActiveCard = column + row * sMemory2ResultColsPerDifficulty[mDifficulty];
                }
            }
            if (lastActiveCard != MEMORY2_NO_CARD) {
                mCards[lastActiveCard].state = CARD_FLY_AWAY;
            }
        }
        mMessageVisible = 0;
    }

    HideCursor();
    mState = STATE_EXIT;
}

void dScMgMemory2_c::ResultTurnCards() {
    if (mCardTimer) {
        mCardTimer--;
        return;
    }
    if (mPairsFound >= mTargetPairs) {
        mState = STATE_EXIT;
        mCardTimer = 0;
        return;
    }
    {
        int cardsToReveal = 0;
        int cardIndex = 0;
        for (; cardIndex < CARD_NUM; cardIndex++) {
            if (mCards[cardIndex].active != 0) {
                if (mCards[cardIndex].state == CARD_SELECT) {
                    mCards[cardIndex].state = CARD_FLIP_UP;
                    cardsToReveal++;
                }
            }
        }
        if (cardsToReveal <= MEMORY2_PAIR_SIZE) {
            Sound::PlayBank2_2D(NCS_SE_MGM_C_TURN_ALL1);
        } else {
            Sound::PlayBank2_2D(NCS_SE_MGM_C_TURN_ALL2);
        }
    }
    mSubstate = RESULT_FINISH;
    ShowCursor();
    mCardTimer = MEMORY2_FLIP_ALL_FRAMES;
}

void dScMgMemory2_c::ResultReward() {
    if (mCardTimer != 0) {
        mCardTimer--;
        if (mCardTimer != 0) {
            return;
        }
        if (mPairsFound < mTargetPairs) {
            return;
        }
        MgCoins_StartPayout(MEMORY2_COINS_PER_LIFE * (MEMORY2_MAX_MISSES - mMisses));
        return;
    }
    if (gMgCoinsStatus == 1) {
        mCardTimer = 0;
        mSubstate = RESULT_TURN_CARDS;
    }
}

void dScMgMemory2_c::ResultWait() {
    dScMgBase_c *scene;

    if (mResultTimer != 0) {
        mResultTimer--;
        if ((short)mResultTimer > 0)
            return;
        mResultTimer = 0;
        if (mPairsFound >= mTargetPairs) {
            if (mMisses == 0)
                Mg_SetPerfectBanner();
            Mg_SetSharedState(MG_STATE_WIN);
            scene = gMgScene;
            if (scene != 0) {
                if (scene->mHudScore < MG_COUNTER_MAX)
                    scene->mHudScore += 1;
                if (scene->mHudScore > scene->mBestHudScore)
                    scene->mBestHudScore = scene->mHudScore;
            }
            Mg_SubmitScore(gMgScene != 0 ? gMgScene->mHudScore : 0);
            mDealer.PlayWin();
        } else {
            Mg_SetSharedState(MG_STATE_LOSE);
            scene = gMgScene;
            if (scene != 0) {
                if (scene->mHudScore > 0)
                    scene->mHudScore -= 1;
            }
            mDealer.PlayLose();
        }
    } else {
        mPromptEnabled = 0;
        mCardTimer = MEMORY2_CARD_DELAY_FRAMES;
    }
}

void dScMgMemory2_c::RoundReveal() {
    unsigned short *timer;
    if (mCardTimer != 0) {
        timer = &mCardTimer;
        *timer = *timer - 1;
        if ((short)mCardTimer > 0) {
            return;
        }
        InitPlayers();
        return;
    }
    {
        long i;
        for (i = 0; i < CARD_NUM; i++) {
            mCards[i].state = CARD_SELECT;
        }
    }
    mSubstate = ROUND_START;
    mState = STATE_JUDGE_PAIRS;
}

void dScMgMemory2_c::RoundWaitDeal() {
    int pending = 0;
    int cardIndex;
    int j;
    for (cardIndex = 0; cardIndex < CARD_NUM; cardIndex++) {
        if (mCards[cardIndex].active != 0) {
            if (mCards[cardIndex].state != CARD_IDLE) {
                pending++;
                break;
            }
        }
    }
    if (pending != 0)
        return;
    for (j = 0; j < CARD_NUM; j++)
        mCards[j].state = CARD_SELECT;
    mSubstate = ROUND_START;
    mState = STATE_JUDGE_PAIRS;
}

void dScMgMemory2_c::RoundReadyCards() {
    int pending = 0;
    int cardIndex;
    int j;
    for (cardIndex = 0; cardIndex < CARD_NUM; cardIndex++) {
        if (mCards[cardIndex].active != 0) {
            if (mCards[cardIndex].state == CARD_SELECT)
                mCards[cardIndex].state = CARD_IDLE;
        }
    }
    for (j = 0; j < CARD_NUM; j++) {
        if (mCards[j].active != 0) {
            if (mCards[j].state != CARD_IDLE) {
                pending++;
                break;
            }
        }
    }
    if (pending == 0)
        mSubstate = ROUND_WAIT_DEAL;
}

void dScMgMemory2_c::RoundHideCards() {
    int pending;
    int i;
    int j;
    if (mPreviewTimer != 0) {
        mPreviewTimer--;
        return;
    }
    for (i = 0; i < CARD_NUM; i++) {
        if (mCards[i].active != 0) {
            if (mCards[i].state == CARD_WAIT)
                mCards[i].state = CARD_FLIP_DOWN;
        }
    }

    pending = 0;
    for (j = 0; j < CARD_NUM; j++) {
        if (mCards[j].active != 0) {
            unsigned char cardState = mCards[j].state;
            if ((cardState != CARD_IDLE) && (cardState != CARD_FLIP_DOWN)) {
                pending++;
                break;
            }
        }
    }

    if (pending == 0) {
        mSubstate = ROUND_READY_CARDS;
    }
}

void dScMgMemory2_c::RoundShowCards() {
    int queued = 0;
    int shown = 0;
    int previewIndex;

    for (previewIndex = 0; previewIndex < MEMORY2_NUM_PREVIEW_CARDS; previewIndex++) {
        unsigned char cardIndex = mPreviewCards[previewIndex];
        if (cardIndex == MEMORY2_NO_CARD)
            continue;
        if (mCards[cardIndex].active != 0) {
            if (mCards[cardIndex].state == CARD_IDLE) {
                mCards[cardIndex].state = CARD_FLIP_UP;
                mPreviewCards[previewIndex] = MEMORY2_NO_CARD;
                shown++;
            }
        } else {
            mPreviewCards[previewIndex] = MEMORY2_NO_CARD;
        }
        queued++;
    }

    if (shown == 1)
        Sound::PlayBank2_2D(NCS_SE_MGM_C_TURN_LS);
    else if (shown == MEMORY2_PAIR_SIZE)
        Sound::PlayBank2_2D(NCS_SE_MGM_C_TURN_ALL1);
    else if (shown >= 3) /* three or more cards shown at once */
        Sound::PlayBank2_2D(NCS_SE_MGM_C_TURN_ALL2);
    if (queued != 0)
        return;
    mSubstate = ROUND_HIDE_CARDS;
    mPreviewTimer = mDifficulty * MEMORY2_PREVIEW_STEP_FRAMES + MEMORY2_PREVIEW_BASE_FRAMES;
}

void dScMgMemory2_c::RoundDealFourth() {
    int cardIndex;

    if (mDealSignals < MEMORY2_DEAL_SIGNALS_FOURTH) {
        return;
    }
    cardIndex = mTargetPairs * 2 - 1 - mCardsDealt;
    mCards[cardIndex].active = 1;
    mCardsDealt++;
    if (mCardsDealt >= sMemory2FourthDealsPerDifficulty[mDifficulty]) {
        mSubstate = ROUND_SHOW_CARDS;
    }
}

/* Once the dealer has signaled three deal steps, activate and count the
 * next card. At the
 * difficulty's limit (sMemory2HardDealsPerMode) move to substate 5 on difficulty 1, 4
 * otherwise. */
void dScMgMemory2_c::RoundDealHard() {
    int cardIndex;
    if (mDealSignals < MEMORY2_DEAL_SIGNALS_HARD) {
        return;
    }
    cardIndex = mTargetPairs * 2 - 1 - mCardsDealt;
    mCards[cardIndex].active = 1;
    mCardsDealt++;
    if (mCardsDealt >= sMemory2HardDealsPerMode[mDifficulty]) {
        if (mDifficulty == 1)
            mSubstate = ROUND_SHOW_CARDS;
        else
            mSubstate = ROUND_DEAL_FOURTH;
    }
}

void dScMgMemory2_c::RoundDealNormal() {
    int cardIndex;
    if (mDealSignals < MEMORY2_DEAL_SIGNALS_NORMAL) {
        return;
    }
    cardIndex = mTargetPairs * 2 - 1 - mCardsDealt;
    mCards[cardIndex].active = 1;
    mCardsDealt++;
    if (mCardsDealt >= sMemory2NormalDealsPerDifficulty[mDifficulty]) {
        mSubstate = ROUND_DEAL_HARD;
    }
}

void dScMgMemory2_c::RoundDealEasy() {
    int cardIndex;
    if (mDealSignals < 1) {
        return;
    }
    cardIndex = mTargetPairs * 2 - 1 - mCardsDealt;
    mCards[cardIndex].active = 1;
    mCardsDealt++;
    if (mCardsDealt >= sMemory2EasyDealsPerDifficulty[mDifficulty]) {
        mSubstate = ROUND_DEAL_NORMAL;
    }
}

void dScMgMemory2_c::RoundStart() {
    mDealSignals = 0;
    mCardsDealt = 0;
    if (mDifficulty == 1)
        mDealer.StartShuffle(MEMORY2_SHUFFLE_ROUNDS, MEMORY2_DEAL_SIGNALS_HARD, &mDealSignals);
    else
        mDealer.StartShuffle(MEMORY2_SHUFFLE_ROUNDS, MEMORY2_DEAL_SIGNALS_FOURTH, &mDealSignals);
    mDealer.mReserved = 1;
    mSubstate = ROUND_DEAL_EASY;
    if (mPromptBlinkCount == 0) {
        mPromptEnabled = 1;
        mPromptBlinkCount = 1;
        mPromptBlinkTimer = 0;
    }
}

void dScMgMemory2_c::ShuffleCards() {
    for (int cardIndex = 0; cardIndex < VALUE_NUM; cardIndex++)
        mValueCounts[cardIndex] = 0;
    for (int cardIndex = 0; cardIndex < MEMORY2_NUM_PREVIEW_CARDS; cardIndex++)        mPreviewCards[cardIndex] = MEMORY2_NO_CARD;

    u8 difficulty = mDifficulty;
    if (difficulty == 0) {
        int cardIndex;
        for (cardIndex = 0; cardIndex < MEMORY2_PAIR_SIZE * MEMORY2_PAIRS_EASY; cardIndex++) {
            u32 cardValue = 1 + MG_RAND(MEMORY2_PAIRS_EASY);
            for (;;) {
                if (mValueCounts[cardValue] < MEMORY2_PAIR_SIZE) {
                    mCards[cardIndex].value = cardValue;
                    mValueCounts[cardValue]++;
                    break;
                }
                cardValue = 1 + MG_RAND(MEMORY2_PAIRS_EASY);
            }
        }
        int positionIndex;
        for (positionIndex = 0; positionIndex < MEMORY2_PAIR_SIZE * MEMORY2_PAIRS_EASY; positionIndex++) {
            mCards[positionIndex].x = FX32_CONST(128);
            mCards[positionIndex].y = -FX32_CONST(128);
            mCards[positionIndex].speed = FX32_CONST(8);
            mCards[positionIndex].visible = 1;
            mCards[positionIndex].state = 0;
        }
        ChoosePreviewCards();
        return;
    } else if (difficulty == 1) {
        int cardIndex;
        for (cardIndex = 0; cardIndex < MEMORY2_PAIR_SIZE * MEMORY2_PAIRS_MEDIUM; cardIndex++) {
            u32 cardValue = 1 + MG_RAND(MEMORY2_PAIRS_MEDIUM);
            for (;;) {
                if (mValueCounts[cardValue] < MEMORY2_PAIR_SIZE) {
                    mCards[cardIndex].value = cardValue;
                    mValueCounts[cardValue]++;
                    break;
                }
                cardValue = 1 + MG_RAND(MEMORY2_PAIRS_MEDIUM);
            }
        }
        int positionIndex;
        for (positionIndex = 0; positionIndex < MEMORY2_PAIR_SIZE * MEMORY2_PAIRS_MEDIUM; positionIndex++) {
            mCards[positionIndex].x = FX32_CONST(128);
            mCards[positionIndex].y = -FX32_CONST(128);
            mCards[positionIndex].speed = FX32_CONST(8);
            mCards[positionIndex].visible = 1;
            mCards[positionIndex].state = 0;
        }
        ChoosePreviewCards();
        return;
    } else {
        int cardIndex;
        for (cardIndex = 0; cardIndex < CARD_NUM; cardIndex++) {
            u32 cardValue = 1 + MG_RAND(MEMORY2_PAIRS_HARD);
            for (;;) {
                if (mValueCounts[cardValue] < MEMORY2_PAIR_SIZE) {
                    mCards[cardIndex].value = cardValue;
                    mValueCounts[cardValue]++;
                    break;
                }
                cardValue = 1 + MG_RAND(MEMORY2_PAIRS_HARD);
            }
        }
        int positionIndex;
        for (positionIndex = 0; positionIndex < CARD_NUM; positionIndex++) {
            mCards[positionIndex].x = FX32_CONST(128);
            mCards[positionIndex].y = -FX32_CONST(128);
            mCards[positionIndex].speed = FX32_CONST(8);
            mCards[positionIndex].visible = 1;
            mCards[positionIndex].state = 0;
        }
        ChoosePreviewCards();
        return;
    }
}

void dScMgMemory2_c::ChoosePreviewCards() {
    int difficulty = mDifficulty;
    int previewCount = sMemory2PreviewCountPerDifficulty[difficulty];
    int cardCount = sMemory2PreviewTimePerDifficulty[difficulty];
    int previewIndex;
    for (previewIndex = 0; previewIndex < previewCount; previewIndex++) {
        int cardIndex = MG_RAND(cardCount);
        if (previewIndex != 0) {
            int duplicate;
            int previousIndex;
            do {
                duplicate = 0;
                for (previousIndex = 0; previousIndex < previewIndex; previousIndex++) {
                    if (cardIndex == mPreviewCards[previousIndex]) {
                        duplicate++;
                        break;
                    }
                }
                if (duplicate == 0)
                    break;
                cardIndex = MG_RAND(cardCount);
            } while (1);
        }
        mPreviewCards[previewIndex] = cardIndex;
    }
}

void dScMgMemory2_c::ResetGame() {
    int i;
    int j;

    for (i = 0; i < CARD_NUM; i++) {
        mCards[i].x = 0;
        mCards[i].y = 0;
        mCards[i].speed = 0;
        mCards[i].angle = 0;
        mCards[i].animTimer = 0;
        mCards[i].value = 0;
        mCards[i].unusedFlag = 0;
        mCards[i].visible = 0;
        mCards[i].active = 0;
        mCards[i].state = 0;
        mCards[i].frame = 0;
        mCards[i].flyAwayStarted = 0;
    }
    for (j = 0; j < MEMORY2_NUM_PLAYERS; j++) {
        mPlayers[j].x = 0;
        mPlayers[j].y = 0;
        mPlayers[j].speed = 0;
        mPlayers[j].delay = 0;
        mPlayers[j].angle = 0;
        mPlayers[j].active = 0;
        mPlayers[j].dropped = 0;
        mPlayers[j].state = 0;
    }
    mCursor.visible = 0;
    mCursor.enabled = 0;
    mCursor.frame = 0;
    mState = MEMORY2_SETUP;
    mSubstate = 0;
    mRoundTimer = 0;
    mCardTimer = 0;
    mResultTimer = 0;
    mPairsFound = 0;
    mSelectedCount = 0;
    mUnusedCount = 0;
    mMisses = 0;
    for (i = 0; i < MEMORY2_PAIR_SIZE; i++) {
        mSelectedValues[i] = 0;
        mSelectedCards[i] = 0;
    }
    for (j = 0; j < VALUE_NUM; j++)
        mValueCounts[j] = 0;
    mMessageVisible = 1;
    mInputSeen = 0;
}

void dScMgMemory2_c::StateExit() {
    UpdateCards();
    if (mCardTimer)
        mCardTimer -= 1;
}

void dScMgMemory2_c::StateResult() {
    (this->*sMemory2ResultTable[mSubstate])();
}

void dScMgMemory2_c::StateJudge() {
    UpdateCards();
    JudgePair();
    CheckFinished();
}

void dScMgMemory2_c::StatePlay() {
    int roundState = mSubstate;
    (this->*sMemory2RoundTable[roundState])();
    UpdateCards();
}

void dScMgMemory2_c::StateSetup() {
    SetupDifficulty();
    ShuffleCards();
    FreeGfxSlotsById(MG_BANNER_NONE);
    mDealer.PlayIdle();
    mState = STATE_PLAY;
}

void dScMgMemory2_c::SetupDifficulty() {
    mDifficulty = MEMORY2_DIFFICULTY_EASY;
    mTargetPairs = MEMORY2_PAIRS_EASY;
    int score = mHudScore;
    if (score >= MEMORY2_HARD_SCORE) {
        mDifficulty = MEMORY2_DIFFICULTY_HARD;
        mTargetPairs = MEMORY2_PAIRS_HARD;
        return;
    }
    if (score >= MEMORY2_MEDIUM_SCORE) {
        mDifficulty = 1;
        mTargetPairs = MEMORY2_PAIRS_MEDIUM;
    }
}

void dScMgMemory2_c::OnDealDone() {
    MgCoins_PlaceBet(mMaxMisses);
}

int dScMgMemory2_c::CanEndState(int /* mode */) {
    if (mState == STATE_RESULT && mSubstate == RESULT_WAIT) {
        if (mDealer.IsIdle() == 0)
            return 0;
        mSubstate = RESULT_REWARD;
        FreeGfxSlotsById(MG_BANNER_NONE);
    }
    return mState == STATE_EXIT;
}

/* Clear the board, go back to StateSetup and reload the miss limit. */
void dScMgMemory2_c::StartRound(int /* arg */) {
    dScMgBase_c *scene;
    int missLimit;
    ResetGame();
    mState = STATE_SETUP;
    scene = gMgScene;
    missLimit = 0;
    if (scene != 0)
        missLimit = scene->mCredits;
    if (missLimit >= MEMORY2_MAX_MISSES)
        missLimit = MEMORY2_MAX_MISSES;
    MgCoins_Reset();
    gMgCoinsShowDelta = 1;
    mMaxMisses = missLimit;
}

/* Vtable slot 9: set the camera, then draw credits, coins, the message,
 * cursor, cards and dealer. */
s32 dScMgMemory2_c::Render() {
    Camera_InitDealerView(&mCamera);
    DrawCredits(MEMORY2_CREDITS_X, MEMORY2_CREDITS_Y, 0);
    MgCoins_Draw();
    DrawMessage();
    DrawCursor();
    DrawCards();
    mDealer.Draw();
    return 1;
}

/* Vtable slot 6: run the current state, then the two per-frame calls every
 * minigame in this family makes. __sinit_ov006_021314e4 fills the state table
 * with StateSetup, StatePlay, StateJudge, StateResult and StateExit. */
s32 dScMgMemory2_c::Behavior() {
    (this->*sMemory2StateTable[mState])();
    MgCoins_Update();
    mDealer.Update();
    return 1;
}

/* Vtable slot 0: load the language's card art into both OBJ banks with the
 * shared palette, reset the board, then set up the timer and the dMeter_c.
 * LoadCard2SubBg3 is the shared free function that loads the sub-screen
 * card background. */
s32 dScMgMemory2_c::InitResources() {
    void *art;
    void *palette;

    gMainScreenLayers = DISPLAY_LAYER_BG0 | DISPLAY_LAYER_OBJ;
    LoadCard2SubBg3(this);
    art = LoadFile(sMemory2CardNcgByLanguage[GetGameLanguage()]);
    palette = LoadFile(ASSET_D_2D_MG_CARD_NCL_BIN);
    DecompressLZ16(art, G2_GetOBJCharPtr());
    GX_LoadOBJPltt(palette, 0, MEMORY2_OBJ_PLTT_BYTES);
    DecompressLZ16(art, G2S_GetOBJCharPtr());
    GXS_LoadOBJPltt(palette, 0, MEMORY2_OBJ_PLTT_BYTES);
    Deallocate(art);
    Deallocate(palette);
    gSubScreenLayers = DISPLAY_LAYER_BG3 | DISPLAY_LAYER_OBJ;
    ResetGame();
    /* 0x4660..0x471c is dScMgSingle3DBase_c's minigame camera. */
    Camera_InitDealerView(&mCamera);
    if (mDealer.Load() == 0)
        return 0;
    mCredits = Mg_GetSavedRecord0();
    mCreditsShown = mCredits;
    mHudScore = Mg_GetSavedRecord1();
    MgCoins_Reset();
    gMgCoinsShowDelta = 1;
    mMaxMisses = MEMORY2_MAX_MISSES;
    Mg_SetTopScreenYOffset(MEMORY2_TOP_SCREEN_Y_OFFSET);
    Mg_PlaceBannersOnTopScreen();
    return 1;
}

void *dScMgMemory2_c_classInit() {
    return new dScMgMemory2_c;
}

/* Static-init globals (was the handwritten __sinit_ov006_021314e4 shard).
 * The sprite-pointer table plus the five PMF state tables plain-copied
 * from the ROM constants, in retail copy order: the permuted sprite
 * pointers, the five main states, the ten round states, the four result
 * states, the seven card states, then the three player states. Native member
 * pointers emit the 29 eight-byte descriptor constants the initializer copies.
 * The manifest binds those compiler-local constants to the configured pmf_ names. */
/* The non-actor profile is interleaved with the member-pointer constants. */
extern "C" BaseSpawnInfo<void> g_profile_MG_MEMORY_J = {dScMgMemory2_c_classInit, 0x016b, 0x016b};

extern "C" OamAttr *sMgCardSprites[];

OamAttr *sMemory2CardSprites[23] = {
    sMgCardSprites[0],  sMgCardSprites[1],  sMgCardSprites[2],  sMgCardSprites[11],
    sMgCardSprites[12], sMgCardSprites[13], sMgCardSprites[14], sMgCardSprites[3],
    sMgCardSprites[4],  sMgCardSprites[5],  sMgCardSprites[6],  sMgCardSprites[9],
    sMgCardSprites[10], sMgCardSprites[7],  sMgCardSprites[8],  sMgCardSprites[15],
    sMgCardSprites[16], sMgCardSprites[17], sMgCardSprites[18], sMgCardSprites[19],
    sMgCardSprites[20], sMgCardSprites[21], sMgCardSprites[22],
};
dScMgMemory2_cState sMemory2StateTable[5] = {
    &dScMgMemory2_c::StateSetup,  &dScMgMemory2_c::StatePlay, &dScMgMemory2_c::StateJudge,
    &dScMgMemory2_c::StateResult, &dScMgMemory2_c::StateExit,
};
dScMgMemory2_cState sMemory2RoundTable[10] = {
    &dScMgMemory2_c::RoundStart,      &dScMgMemory2_c::RoundDealEasy,
    &dScMgMemory2_c::RoundDealNormal, &dScMgMemory2_c::RoundDealHard,
    &dScMgMemory2_c::RoundDealFourth, &dScMgMemory2_c::RoundShowCards,
    &dScMgMemory2_c::RoundHideCards,  &dScMgMemory2_c::RoundReadyCards,
    &dScMgMemory2_c::RoundWaitDeal,   &dScMgMemory2_c::RoundReveal,
};
dScMgMemory2_cState sMemory2ResultTable[4] = {
    &dScMgMemory2_c::ResultWait,
    &dScMgMemory2_c::ResultReward,
    &dScMgMemory2_c::ResultTurnCards,
    &dScMgMemory2_c::ResultFinish,
};
dScMgMemory2_cCardState sMemory2CardTable[7] = {
    &dScMgMemory2_c::CardMove,    &dScMgMemory2_c::CardIdle, &dScMgMemory2_c::CardSelect,
    &dScMgMemory2_c::CardFlipUp,  &dScMgMemory2_c::CardWait, &dScMgMemory2_c::CardFlipDown,
    &dScMgMemory2_c::CardFlyAway,
};
dScMgMemory2_cCardState sMemory2PlayerTable[3] = {
    &dScMgMemory2_c::PlayerDrop,
    &dScMgMemory2_c::PlayerMove,
    &dScMgMemory2_c::PlayerWait,
};

/* Board delay, then the card-list words through sMCarloSecondPick. */
short sMCarloBoardDelay[16];
