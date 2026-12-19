//cpp
/* Memory Match. Twelve cards sit on the touch screen; two equal values
 * are a pair, and too many misses ends the round.
 *
 * leftovers:
 *   - func_ and data_ helpers are still the linker names.
 *   - CheckFinished reads mCredits through WordAt. As a plain member the
 *     multiply-add takes its registers the other way round.
 *   - DrawCards still steps a `char *` cursor over the cards; mCards[i]
 *     does not match there (measured; see the function).
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum d_s_mg_memory_AssetId {
    ASSET_D_2D_MG_CARD_NCL_BIN = 0x00bb,
    ASSET_D_2D_MG_CARD_NCG_BIN = 0x00ba,
    ASSET_D_2D_MG_CARD_S_NCG_BIN = 0x00bc,
    ASSET_D_2D_MG_CARD_F_NCG_BIN = 0x00b7,
    ASSET_D_2D_MG_CARD_G_NCG_BIN = 0x00b8,
    ASSET_D_2D_MG_CARD_I_NCG_BIN = 0x00b9
};

#define MEMORY_PLAYER_REST_X     12  /* a player's rest x is 12 + 16 * player (pixels) */
#define MEMORY_PLAYER_REST_STEP  16
#define MEMORY_PLAYER_REST_Y     44  /* the rest y is -44 */
#define MEMORY_ARRIVE_RADIUS     3   /* a player this close to its rest spot stops */
#define MEMORY_CARD_ARRIVE_RADIUS 6  /* same for a flying card */
#define MEMORY_CARD_TOUCH_HALF_W 0x10
#define MEMORY_CARD_TOUCH_HALF_H 0x16
#define MEMORY_MAX_MISSES        3
#define MEMORY_COINS_PER_LIFE    6   /* payout per miss left */
#define MEMORY_FLIP_ALL_FRAMES   32
#define MEMORY_MESSAGE_X         0xe0 /* x, y of the score tally drawn as the on-screen message */
#define MEMORY_MESSAGE_Y         0x14
#define MEMORY_CURSOR_X          0xe0 /* x, y of the blinking cursor sprite */
#define MEMORY_CURSOR_Y          0xa0
#define MEMORY_CREDITS_X         0xc
#define MEMORY_CREDITS_Y         0xc
#define MEMORY_CURSOR_BLINK_FRAMES 20 /* frames per blink phase */
#define MEMORY_DROP_STAGGER_FRAMES 16 /* delay between one miss marker dropping and the next */
#define MEMORY_RESULT_WAIT_FRAMES  64 /* mResultTimer when a round ends (RESULT_WAIT) */
#define MEMORY_CARD_DELAY_FRAMES   16 /* mCardTimer after the cards are set up */
#define MEMORY_DIFFICULTY_EASY       0 /* mDifficulty: set from mHudScore in SetupDifficulty (1 is the medium layout) */
#define MEMORY_DIFFICULTY_HARD       2
#define MEMORY_FLIP_TIME_MASK        0xff /* the flip frame-time table holds bytes in u16 slots */
#define MEMORY_PAIR_SIZE         2   /* equal cards that make a pair */
#define MEMORY_FLIP_FRAMES       5   /* flip animation frames per card value in sMemoryCardFrameSprites */
#define MEMORY_LAST_FLIP_FRAME   4
#define MEMORY_CARD_W            0x18 /* card sprite width, px */
#define MEMORY_FLY_CATCHUP_PX    4   /* a flying card within this distance of the next one pushes it off too */
#define MEMORY_EASY_COLUMNS      4   /* cards per row on the easy 4x3 layout */
#define MEMORY_EASY_ROWS         3   /* rows on the easy 4x3 layout */
#define MEMORY_MEDIUM_ROWS       2   /* rows on the 5x2 layout */
#define MEMORY_MEDIUM_COLUMNS    5   /* cards per row on the 5x2 layout */
#define MEMORY_MEDIUM_FIRST_CARD 2   /* the 5x2 layout skips the first two slots */
#define MEMORY_HARD_ROW0_LAST    6   /* the full 12-card layout's rows end at cards 6 and 11 */
#define MEMORY_HARD_ROW1_FIRST   7
#define MEMORY_PAIRS_EASY        4   /* mTargetPairs per difficulty (also the number of card values in play) */
#define MEMORY_PAIRS_MEDIUM      5
#define MEMORY_PAIRS_HARD        6
#define MEMORY_MEDIUM_SCORE      5   /* mHudScore needed for difficulty 1 */
#define MEMORY_HARD_SCORE        10  /* mHudScore needed for difficulty 2 */
#define MEMORY_DEAL_SIGNALS_NORMAL 2 /* deal signals the dealer must raise before each card is placed */
#define MEMORY_DEAL_SIGNALS_HARD   3
#define MEMORY_SHUFFLE_ROUNDS    4
#define MEMORY_OBJ_PLTT_BYTES    0x100
#define MEMORY_TOP_SCREEN_Y_OFFSET 0x20

#include "dScMgMemory_c.h"
#include "nitro/hw/registers.h"
#include "common.h"
#include "types.h"
#include "PlayerInput.h"
#include "decl_common.h"
#include "LevelRng.h"
#include "math/CalcLib.h"
#include "Sound.h"
#include "SpawnInfo.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "nitro/gx/gx_load.h"
#include "nitro/gx/gx_bgcnt.h"
#include "sound_data.h"
#include "mg_limits.h"
#include "mg_banner_ids.h"

namespace cstd {
s16 atan2(s32, s32);
}

/* State numbers follow the card PMF table initialized by
 * __sinit_ov006_021311c8. These descriptive names are reconstructed. */
enum MemoryCardState {
    CARD_MOVING = 0,
    CARD_IDLE = 1,
    CARD_SELECTABLE = 2,
    CARD_FLIPPING_UP = 3,
    CARD_WAITING = 4,
    CARD_FLIPPING_DOWN = 5,
    CARD_FLYING_AWAY = 6
};

typedef void (dScMgMemory_c::*dScMgMemory_cState)();
typedef void (dScMgMemory_c::*dScMgMemory_cCardState)(int);
typedef void (dScMgMemory_c::*dScMgMemory_cPlayerState)(int);
extern "C" dScMgMemory_cState sMemoryResultTable[];
extern "C" dScMgMemory_cState sMemoryStateTable[];
extern dScMgMemory_cState sMemoryRoundTable[];
extern dScMgMemory_cCardState sMemoryCardTable[];
/* daPly_c markers use the int-argument handlers, like the card handlers. */
extern "C" dScMgMemory_cPlayerState sMemoryPlayerTable[];

extern "C" {
extern void Hud_RenderSprite(OamAttr *a0, int a1, int a2, int a3, int a4);
extern u16 sMemoryCardFrameSprites[];
extern OamAttr *sMemoryCardSprites[];
extern unsigned short sMemoryFlipFrameTimes[];
extern void Mg_SaveRecordPair(int a, int b);
extern u16 *sMemoryCardPositionsPerDifficulty[];
extern short gMgCoinsStatus;
extern void Mg_SetSharedState(int c);
extern void Mg_SubmitScore(int self);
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
void MgCoins_StartLoseOneMore(void);
extern void MgCoins_StartPayout(int);
extern void Mg_SetPerfectBanner(void);
void MgCoins_Update(void);
void LoadCard2SubBg3(void *);
void MgCoins_Reset(void);
void Mg_PlaceBannersOnTopScreen(void);

/* Load-bearing: source order, and the opt pragma on DrawCards. Under
 * deferred emission the last pragma setting wins for the whole file;
 * defer_codegen off lets push/pop scope it to one function. */
#pragma defer_codegen off

/* Both D1 and D0 come from this one definition. */
dScMgMemory_c::~dScMgMemory_c() {
    /* mDealer is destroyed automatically before the inherited scene. */
}

void dScMgMemory_c::DrawMessage() {
    if (mMessageVisible == 0)
        return;
    DrawScoreTally(MEMORY_MESSAGE_X, MEMORY_MESSAGE_Y, 1);
}

void dScMgMemory_c::DrawCursor() {
    if (mCursor.enabled == 0)
        return;
    DrawBlinkSprite(MEMORY_CURSOR_X, MEMORY_CURSOR_Y);
}

void dScMgMemory_c::UpdateCursor() {
    if (mCursor.visible == 0)
        return;

    {
        /* Kept (#821 r83): blinkTimer++, += 1 and `++blinkTimer < 20` on the
           member all lose the ROM's register-held timer address. */
        unsigned short *timer = &mCursor.blinkTimer;
        *timer = *timer + 1;
        if (*timer < MEMORY_CURSOR_BLINK_FRAMES)
            return;
        *timer = 0;
    }
    mCursor.frame++;
    mCursor.frame &= 1;
}

void dScMgMemory_c::ShowCursor() {
    mCursor.visible = 1;
    mCursor.enabled = 1;
    mCursor.x = FX32_CONST(128);
    mCursor.y = FX32_CONST(168);
    mCursor.blinkTimer = 0;
    mCursor.frame = 0;
}

void dScMgMemory_c::HideCursor() {
    mCursor.visible = 0;
    mCursor.enabled = 0;
}

void dScMgMemory_c::PlayerWait(int /* player */) {}

void dScMgMemory_c::PlayerMove(int player) {
    int targetX = player * MEMORY_PLAYER_REST_STEP + MEMORY_PLAYER_REST_X;
    int dx, dy;

    dx = targetX - (mPlayers[player].x >> 12);
    dy = -MEMORY_PLAYER_REST_Y - (mPlayers[player].y >> 12);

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
    dy = -MEMORY_PLAYER_REST_Y - (mPlayers[player].y >> 12);

    if (dx < -MEMORY_ARRIVE_RADIUS)
        return;
    if (dx > MEMORY_ARRIVE_RADIUS)
        return;
    if (dy < -MEMORY_ARRIVE_RADIUS)
        return;
    if (dy > MEMORY_ARRIVE_RADIUS)
        return;

    mPlayers[player].x = targetX << 12;
    mPlayers[player].y = -FX32_CONST(44);
    mPlayers[player].state = PLAYER_WAIT;
}

void dScMgMemory_c::PlayerDrop(int player) {
    short *delay = &mPlayers[player].delay;
    if (*(unsigned short *)delay != 0) {
        *delay = *(unsigned short *)delay - 1;
        if (*delay < 0)
            *delay = 0;
        return;
    }
    mPlayers[player].x = FX32_CONST(12);
    mPlayers[player].y = FX32_CONST(12);
    mPlayers[player].dropped = 1;
    mPlayers[player].state = PLAYER_MOVE;
    mPlayers[player].speed = FX32_CONST(0.75);
}

void dScMgMemory_c::InitPlayers() {
    int markerCount;
    int playerIndex;
    int stagger;

    if (gMgScene != 0)
        markerCount = gMgScene->mCredits;
    else
        markerCount = 0;
    if (markerCount >= MEMORY_MAX_MISSES)
        markerCount = MEMORY_MAX_MISSES;

    playerIndex = 0;
    mMaxMisses = (unsigned char)markerCount;
    if (markerCount <= 0)
        return;

    stagger = 0;
    do {
        mPlayers[playerIndex].active = 1;
        mPlayers[playerIndex].state = PLAYER_DROP;
        mPlayers[playerIndex].delay = stagger;
        playerIndex++;
        stagger += MEMORY_DROP_STAGGER_FRAMES;
    } while (playerIndex < markerCount);
}

inline int *WordAt(char *p) {
    return (int *)p;
}

void dScMgMemory_c::CheckFinished() {
    if (mPairsFound >= mTargetPairs) {
        mResultTimer = MEMORY_RESULT_WAIT_FRAMES;
        mState = STATE_RESULT;
        mSubstate = RESULT_WAIT;
        /* Read mCredits through WordAt: as a plain member the multiply-add
           takes its registers the other way round (4 of 41 words, measured
           2026-11-16). The same 4 words with the operands swapped, `6 * (3 -
           mMisses)`, `(int)mMisses`, this->mCredits, a named bonus / credits
           / score / left / misses (s32 or u8) local, `int *credits =
           &mCredits`, `*&mCredits` and `*(int *)(char *)&mCredits`; only the
           inline call moves the load. */
        Mg_SaveRecordPair(*WordAt((char *)&mCredits) + (MEMORY_MAX_MISSES - mMisses) * MEMORY_COINS_PER_LIFE, mHudScore + 1);
    }
    if (mMisses >= mMaxMisses) {
        mResultTimer = MEMORY_RESULT_WAIT_FRAMES;
        mState = STATE_RESULT;
        mSubstate = RESULT_WAIT;
        Mg_SaveRecordPair(mCredits, mHudScore - 1);
    }
}

void dScMgMemory_c::JudgePair() {
    int first, second;
    unsigned char *firstState, *secondState;
    if (mSelectedCount < MEMORY_PAIR_SIZE)
        return;
    first = mSelectedCards[0];
    second = mSelectedCards[1];
    firstState = &mCards[first].state;
    if (*firstState != CARD_WAITING)
        return;
    secondState = &mCards[second].state;
    if (*secondState != CARD_WAITING)
        return;
    if (mCards[first].value == mCards[second].value) {
        mCards[first].active = 0;
        mCards[first].visible = 0;
        mCards[second].active = 0;
        mCards[second].visible = 0;
        Sound_PlayBank2_2D(NCS_SE_SYS_CORRECT_CHIME);
        Sound::PlayBank2_2D(NCS_SE_MGM_L_PAIR);
        mPairsFound++;
        mSelectedCount = 0;
    } else {
        Sound_PlayBank2_2D(NCS_SE_SYS_BUZZER);
        mMisses++;
        MgCoins_StartLoseOneMore();
        Sound::PlayBank2_2D(NCS_SE_MGM_L_NOPAIR);
        if (mMisses < mMaxMisses) {
            *firstState = CARD_FLIPPING_DOWN;
            *secondState = CARD_FLIPPING_DOWN;
            mSelectedCount = 0;
        }
    }
}

#pragma push
/* Kept: without it, mCards[i] is 26-27 of 42 words off in every loop form
 * tried (for, do, while, goto), in any declaration order or flag type. The
 * card counter is ranked first and takes sl; the ROM ranks it after the
 * hoisted constants, in r4 (colour only). A card pointer or reference is 36
 * off. With the pragma, mCards[i] gets the right colours but starts the walk
 * with an mla (one word more), which is why the `raw` cursor stays.
 * memory2's DrawCards keeps the same pragma. */
#pragma opt_propagation off
void dScMgMemory_c::DrawCards() {
    /* Kept (#821 r73): mCards[cardIndex] at every use is 0xac of 0xa8 (40
       words off) with the pragma, 0xa8 but 27 off without it.
       r96: the same with a block-scoped `for (int cardIndex ...)` and
       spriteIndex/dimmed declared at first use: unchanged (0xbc of 0xa8
       with the pragma, 27 words off without). */
    char *raw = (char *)this;
    int cardIndex;
    int spriteIndex, dimmed;
    char *cardBase;

    /* sMemoryCardFrameSprites is indexed as [value][frame], five frames per value. */
    cardBase = raw;
    cardIndex = 0;
    do {
        dScMgMemory_c *card = (dScMgMemory_c *)cardBase;
        if (card->mCards[0].visible != 0) {
            dimmed = 0;
            if (mState != STATE_JUDGE_PAIRS)
                dimmed = 1;
            spriteIndex =
                sMemoryCardFrameSprites[card->mCards[0].value * MEMORY_FLIP_FRAMES + card->mCards[0].frame];
            Hud_RenderSprite(sMemoryCardSprites[spriteIndex], card->mCards[0].x >> 12,
                             card->mCards[0].y >> 12, -1, dimmed);
        }
        cardIndex += 1;
        cardBase += sizeof(dMgMemoryCard_c);
    } while (cardIndex < CARD_NUM);
}

#pragma pop

void dScMgMemory_c::UpdateCards() {
    for (int cardIndex = 0; cardIndex < CARD_NUM; cardIndex++) {
        if (mCards[cardIndex].active)
            (this->*sMemoryCardTable[mCards[cardIndex].state])(cardIndex);
    }
}

/* Each branch declares its own row length and counter; declared once at
 * function scope they take other registers. */
void dScMgMemory_c::CardFlyAway(int cardIndex) {
    mCards[cardIndex].x -= FX32_CONST(16);
    if (mCards[cardIndex].flyAwayStarted == 0) {
        if (mDifficulty == 1) {
            if (cardIndex == MEMORY_HARD_ROW0_LAST || cardIndex == CARD_NUM - 1) {
                mCards[cardIndex].flyAwayStarted = 1;
            }
            int remaining = (cardIndex >= MEMORY_HARD_ROW1_FIRST) ? CARD_NUM - cardIndex : MEMORY_HARD_ROW1_FIRST - cardIndex;
            for (int i = 1; i < remaining; i++) {
                if (mCards[cardIndex + i].active != 0) {
                    if (((mCards[cardIndex].x - mCards[cardIndex + i].x) >> 12) <= MEMORY_FLY_CATCHUP_PX) {
                        mCards[cardIndex].flyAwayStarted = 1;
                        mCards[cardIndex + i].state = CARD_FLYING_AWAY;
                        break;
                    }
                }
            }
        } else {
            if ((cardIndex & (MEMORY_EASY_COLUMNS - 1)) == MEMORY_EASY_COLUMNS - 1) {
                mCards[cardIndex].flyAwayStarted = 1;
            }
            int remaining = MEMORY_EASY_COLUMNS - (cardIndex & (MEMORY_EASY_COLUMNS - 1));
            for (int i = 1; i < remaining; i++) {
                if (mCards[cardIndex + i].active != 0) {
                    if (((mCards[cardIndex].x - mCards[cardIndex + i].x) >> 12) <= MEMORY_FLY_CATCHUP_PX) {
                        mCards[cardIndex].flyAwayStarted = 1;
                        mCards[cardIndex + i].state = CARD_FLYING_AWAY;
                        break;
                    }
                }
            }
        }
    }
    if ((mCards[cardIndex].x >> 12) > -MEMORY_CARD_W) {
        return;
    }
    mCards[cardIndex].active = 0;
    mCards[cardIndex].visible = 0;
}

void dScMgMemory_c::CardFlipDown(int cardIndex) {
    unsigned short timer;
    mCards[cardIndex].animTimer += 1;
    timer = mCards[cardIndex].animTimer;
    if (timer < (sMemoryFlipFrameTimes[mCards[cardIndex].frame] & MEMORY_FLIP_TIME_MASK) /* the table holds bytes in u16 slots */)
        return;
    mCards[cardIndex].animTimer = 0;
    mCards[cardIndex].frame -= 1;
    if (mCards[cardIndex].frame == 0)
        mCards[cardIndex].state = CARD_SELECTABLE;
}

void dScMgMemory_c::CardWait(int /* card */) {}

void dScMgMemory_c::CardFlipUp(int card) {
    ++mCards[card].animTimer;
    if (mCards[card].animTimer < (sMemoryFlipFrameTimes[mCards[card].frame] & MEMORY_FLIP_TIME_MASK))
        return;
    mCards[card].animTimer = 0;
    ++mCards[card].frame;
    if (mCards[card].frame > MEMORY_LAST_FLIP_FRAME) {
        mCards[card].frame = MEMORY_LAST_FLIP_FRAME;
        mCards[card].state = CARD_WAITING;
    }
}

void dScMgMemory_c::CardSelect(int card) {
    unsigned int selectionIndex = mSelectedCount;
    unsigned int playerSlot;
    int touchPressed;
    int touchDeltaX;
    int touchDeltaY;
    if (selectionIndex >= MEMORY_PAIR_SIZE) {
        return;
    }
    playerSlot = gActivePlayerSlot;
    touchPressed = 0;
    if (gTouchInfo[gActivePlayerSlot].held != 0) {
        if (gTouchInfo[gActivePlayerSlot].edge != 0) {
            touchPressed = 1;
        }
    }
    if (touchPressed == 0) {
        return;
    }
    touchDeltaX = gTouchInfo[playerSlot].x - (mCards[card].x >> 12);
    touchDeltaY = gTouchInfo[playerSlot].y - (mCards[card].y >> 12);
    if (touchDeltaX < (-MEMORY_CARD_TOUCH_HALF_W)) {
        return;
    }
    if (touchDeltaX > MEMORY_CARD_TOUCH_HALF_W) {
        return;
    }
    if (touchDeltaY < (-MEMORY_CARD_TOUCH_HALF_H)) {
        return;
    }
    if (touchDeltaY > MEMORY_CARD_TOUCH_HALF_H) {
        return;
    }
    mSelectedValues[selectionIndex] = mCards[card].value;
    mSelectedCards[mSelectedCount] = (u8)card;
    ++mSelectedCount;
    mCards[card].state = CARD_FLIPPING_UP;
    PlayBank2AtScreenX(NCS_SE_MGM_C_TURN, mCards[card].x);
    if (mInputSeen != 0) {
        return;
    }
    ++mInputSeen;
    Mg_SaveRecordPair(mCredits, mHudScore);
}

void dScMgMemory_c::CardIdle(int /* card */) {}

void dScMgMemory_c::CardMove(int card) {
    int positionIndex = card * 2;
    u16 *positions = sMemoryCardPositionsPerDifficulty[mDifficulty];
    int dx, dy, targetX, targetY;
    targetX = positions[positionIndex];
    dx = targetX - (mCards[card].x >> 12);
    targetY = positions[positionIndex + 1];
    dy = targetY - (mCards[card].y >> 12);

    mCards[card].angle = (u16)cstd::atan2(dy, dx);

    {
        fx16 c = FX_CosIdx((u16)mCards[card].angle >> 4);
        mCards[card].x += FX_MUL(c, mCards[card].speed);
    }
    {
        fx16 s = FX_SinIdx((u16)mCards[card].angle >> 4);
        mCards[card].y += FX_MUL(s, mCards[card].speed);
    }

    if (dx < -MEMORY_CARD_ARRIVE_RADIUS)
        return;
    if (dx > MEMORY_CARD_ARRIVE_RADIUS)
        return;
    if (dy < -MEMORY_CARD_ARRIVE_RADIUS)
        return;
    if (dy > MEMORY_CARD_ARRIVE_RADIUS)
        return;

    mCards[card].x = targetX << 12;
    mCards[card].y = targetY << 12;
    mCards[card].state = CARD_IDLE;
}

void dScMgMemory_c::ResultFinish() {
    s32 playerSlot;
    s32 fiveCardRow;
    s32 fiveCardColumn;
    s32 fourCardRow;
    s32 fourCardColumn;
    s32 touchPressed;
    u16 *timer;

    UpdateCards();
    UpdateCursor();

    if (mCardTimer != 0) {
        timer = &mCardTimer;
        *timer = (u16)(*timer - 1);
        return;
    }

    playerSlot = gActivePlayerSlot;
    touchPressed = 0;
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
        if (mDifficulty == 1) {
            for (fiveCardRow = 0; fiveCardRow < MEMORY_MEDIUM_ROWS; fiveCardRow++) {
                for (fiveCardColumn = 0; fiveCardColumn < MEMORY_MEDIUM_COLUMNS; fiveCardColumn++) {
                    if (mCards[fiveCardRow * MEMORY_MEDIUM_COLUMNS + fiveCardColumn + MEMORY_MEDIUM_FIRST_CARD].active != 0) {
                        mCards[fiveCardRow * MEMORY_MEDIUM_COLUMNS + fiveCardColumn + MEMORY_MEDIUM_FIRST_CARD].state = CARD_FLYING_AWAY;
                        break;
                    }
                }
            }
        } else {
            for (fourCardRow = 0; fourCardRow < MEMORY_EASY_ROWS; fourCardRow++) {
                for (fourCardColumn = 0; fourCardColumn < MEMORY_EASY_COLUMNS; fourCardColumn++) {
                    if (mCards[fourCardRow * MEMORY_EASY_COLUMNS + fourCardColumn].active != 0) {
                        mCards[fourCardRow * MEMORY_EASY_COLUMNS + fourCardColumn].state = CARD_FLYING_AWAY;
                        break;
                    }
                }
            }
        }
        mMessageVisible = 0;
    }

    HideCursor();
    mState = STATE_EXIT;
}

void dScMgMemory_c::ResultTurnCards() {
    int flipped;
    int cardIndex;
    if (mCardTimer != 0) {
        mCardTimer--;
        return;
    }
    if (mPairsFound >= mTargetPairs) {
        mState = STATE_EXIT;
        mCardTimer = 0;
        return;
    }
    flipped = 0;
    for (cardIndex = 0; cardIndex < CARD_NUM; cardIndex++) {
        if (mCards[cardIndex].active != 0) {
            if (mCards[cardIndex].state == CARD_SELECTABLE) {
                mCards[cardIndex].state = CARD_FLIPPING_UP;
                flipped++;
            }
        }
    }
    if (flipped <= MEMORY_PAIR_SIZE)
        Sound::PlayBank2_2D(NCS_SE_MGM_C_TURN_ALL1);
    else
        Sound::PlayBank2_2D(NCS_SE_MGM_C_TURN_ALL2);
    mSubstate = RESULT_FINISH;
    ShowCursor();
    mCardTimer = MEMORY_FLIP_ALL_FRAMES;
}

void dScMgMemory_c::ResultReward() {
    if (mCardTimer != 0) {
        --mCardTimer;
        if (mCardTimer != 0)
            return;
        if (mPairsFound < mTargetPairs)
            return;
        MgCoins_StartPayout(MEMORY_COINS_PER_LIFE * (MEMORY_MAX_MISSES - mMisses));
        return;
    }
    if (gMgCoinsStatus == 1) {
        mCardTimer = 0;
        mSubstate = RESULT_TURN_CARDS;
    }
}

void dScMgMemory_c::ResultWait() {
    if (mResultTimer != 0) {
        mResultTimer -= 1;
        if ((short)mResultTimer <= 0) {
            mResultTimer = 0;
            if (mPairsFound >= mTargetPairs) {
                if (mMisses == 0)
                    Mg_SetPerfectBanner();
                Mg_SetSharedState(MG_STATE_WIN);
                if (mHudScore < MG_COUNTER_MAX) {
                    mHudScore++;
                }
                if (mHudScore > mBestHudScore)
                    mBestHudScore = mHudScore;
                Mg_SubmitScore(gMgScene ? gMgScene->mHudScore : 0);
                mDealer.PlayWin();
            } else {
                Mg_SetSharedState(MG_STATE_LOSE);
                if (mHudScore > 0) {
                    mHudScore--;
                }
                mDealer.PlayLose();
            }
        }
    } else {
        mPromptEnabled = 0;
        mCardTimer = MEMORY_CARD_DELAY_FRAMES;
    }
}

void dScMgMemory_c::RoundReveal() {
    int cardIndex;
    unsigned short *timer;
    if (mCardTimer != 0) {
        timer = &mCardTimer;
        *timer = *timer - 1;
        if ((short)mCardTimer > 0)
            return;
        InitPlayers();
        return;
    }
    for (cardIndex = 0; cardIndex < CARD_NUM; cardIndex++) {
        mCards[cardIndex].state = CARD_SELECTABLE;
    }
    mSubstate = ROUND_START;
    mState = STATE_JUDGE_PAIRS;
}

/* Round dispatch ignores the result. A void return matches its native PMF
 * contract and preserves the complete emitted body; the historical return
 * type cannot be recovered from the unused value left in r0. */
void dScMgMemory_c::RoundWaitDeal() {
    int waiting = 0;
    for (int cardIndex = 0; cardIndex < CARD_NUM; cardIndex++) {
        if (mCards[cardIndex].active != 0) {
            if (mCards[cardIndex].state != CARD_IDLE) {
                waiting++;
                break;
            }
        }
    }
    if (waiting != 0)
        return;
    for (int cardIndex = 0; cardIndex < CARD_NUM; cardIndex++) {
        mCards[cardIndex].state = CARD_SELECTABLE;
    }
    mSubstate = ROUND_START;
    mState = STATE_JUDGE_PAIRS;
}

void dScMgMemory_c::RoundDealHard() {
    if (mDealSignals < MEMORY_DEAL_SIGNALS_HARD)
        return;
    mCards[CARD_NUM - 1 - mCardsDealt].active = 1;
    ++mCardsDealt;
    if (mCardsDealt >= CARD_NUM)
        mSubstate = ROUND_WAIT_DEAL;
}

void dScMgMemory_c::RoundDealNormal() {
    u8 difficulty;
    if (mDealSignals < MEMORY_DEAL_SIGNALS_NORMAL)
        return;
    mCards[CARD_NUM - 1 - mCardsDealt].active = 1;
    mCardsDealt++;
    difficulty = mDifficulty;
    if (difficulty == 1) {
        if (mCardsDealt >= MEMORY_PAIR_SIZE * MEMORY_PAIRS_MEDIUM)
            mSubstate = ROUND_WAIT_DEAL;
        return;
    }
    if (mCardsDealt < MEMORY_PAIR_SIZE * MEMORY_PAIRS_EASY)
        return;
    if (difficulty != 0)
        mSubstate = ROUND_DEAL_HARD;
    else
        mSubstate = ROUND_WAIT_DEAL;
}

void dScMgMemory_c::RoundDealEasy() {
    if (mDealSignals < 1)
        return;
    mCards[CARD_NUM - 1 - mCardsDealt].active = 1;
    ++mCardsDealt;
    if (mDifficulty == 1) {
        if (mCardsDealt >= MEMORY_PAIRS_MEDIUM)
            mSubstate = ROUND_DEAL_NORMAL;
    } else {
        if (mCardsDealt >= MEMORY_PAIRS_EASY)
            mSubstate = ROUND_DEAL_NORMAL;
    }
}

void dScMgMemory_c::RoundStart() {
    mDealSignals = 0;
    mCardsDealt = 0;
    if (mDifficulty >= MEMORY_DIFFICULTY_HARD)
        mDealer.StartShuffle(MEMORY_SHUFFLE_ROUNDS, MEMORY_DEAL_SIGNALS_HARD, &mDealSignals);
    else
        mDealer.StartShuffle(MEMORY_SHUFFLE_ROUNDS, MEMORY_DEAL_SIGNALS_NORMAL, &mDealSignals);
    mDealer.mReserved = 1;
    mSubstate = ROUND_DEAL_EASY;
    if (mPromptBlinkCount == 0) {
        mPromptEnabled = 1;
        mPromptBlinkCount = 1;
        mPromptBlinkTimer = 0;
    }
}

void dScMgMemory_c::ShuffleCards() {
    int cardValue;

    for (int i = 0; i < VALUE_NUM; i++)
        mValueCounts[i] = 0;

    if (mDifficulty == 0) {
        for (int cardIndex = CARD_NUM - MEMORY_PAIR_SIZE * MEMORY_PAIRS_EASY; cardIndex < CARD_NUM; cardIndex++) {
            cardValue = MG_RAND(MEMORY_PAIRS_EASY) + 1;
            for (;;) {
                if (mValueCounts[cardValue] < MEMORY_PAIR_SIZE) {
                    mCards[cardIndex].value = cardValue;
                    mValueCounts[cardValue]++;
                    break;
                }
                cardValue = MG_RAND(MEMORY_PAIRS_EASY) + 1;
            }
        }
        for (int cardIndex = CARD_NUM - MEMORY_PAIR_SIZE * MEMORY_PAIRS_EASY; cardIndex < CARD_NUM; cardIndex++) {
            mCards[cardIndex].x = FX32_CONST(128);
            mCards[cardIndex].y = -FX32_CONST(128);
            mCards[cardIndex].speed = FX32_CONST(8);
            mCards[cardIndex].visible = 1;
            mCards[cardIndex].state = CARD_MOVING;
        }
    } else if (mDifficulty == 1) {
        for (int cardIndex = MEMORY_MEDIUM_FIRST_CARD; cardIndex < CARD_NUM; cardIndex++) {
            cardValue = MG_RAND(MEMORY_PAIRS_MEDIUM) + 1;
            for (;;) {
                if (mValueCounts[cardValue] < MEMORY_PAIR_SIZE) {
                    mCards[cardIndex].value = cardValue;
                    mValueCounts[cardValue]++;
                    break;
                }
                cardValue = MG_RAND(MEMORY_PAIRS_MEDIUM) + 1;
            }
        }
        for (int cardIndex = MEMORY_MEDIUM_FIRST_CARD; cardIndex < CARD_NUM; cardIndex++) {
            mCards[cardIndex].x = FX32_CONST(128);
            mCards[cardIndex].y = -FX32_CONST(128);
            mCards[cardIndex].speed = FX32_CONST(8);
            mCards[cardIndex].visible = 1;
            mCards[cardIndex].state = CARD_MOVING;
        }
    } else {
        for (int cardIndex = 0; cardIndex < CARD_NUM; cardIndex++) {
            cardValue = MG_RAND(MEMORY_PAIRS_HARD) + 1;
            for (;;) {
                if (mValueCounts[cardValue] < MEMORY_PAIR_SIZE) {
                    mCards[cardIndex].value = cardValue;
                    mValueCounts[cardValue]++;
                    break;
                }
                cardValue = MG_RAND(MEMORY_PAIRS_HARD) + 1;
            }
        }
        for (int cardIndex = 0; cardIndex < CARD_NUM; cardIndex++) {
            mCards[cardIndex].x = FX32_CONST(128);
            mCards[cardIndex].y = -FX32_CONST(128);
            mCards[cardIndex].speed = FX32_CONST(8);
            mCards[cardIndex].visible = 1;
            mCards[cardIndex].state = CARD_MOVING;
        }
    }
}

void dScMgMemory_c::ResetGame() {
    int i;
    int j;
    i = 0;
    do {
        mCards[i].x = 0;
        mCards[i].y = 0;
        mCards[i].speed = 0;
        mCards[i].angle = 0;
        mCards[i].animTimer = 0;
        mCards[i].value = 0;
        mCards[i].unusedFlag = 0;
        mCards[i].visible = 0;
        mCards[i].active = 0;
        mCards[i].state = CARD_MOVING;
        mCards[i].frame = 0;
        mCards[i].flyAwayStarted = 0;
        i++;
    } while (i < CARD_NUM);
    j = 0;
    do {
        mPlayers[j].x = 0;
        mPlayers[j].y = 0;
        mPlayers[j].speed = 0;
        mPlayers[j].delay = 0;
        mPlayers[j].angle = 0;
        mPlayers[j].active = 0;
        mPlayers[j].dropped = 0;
        mPlayers[j].state = PLAYER_DROP;
        j++;
    } while (j < MEMORY_MAX_MISSES);
    mCursor.visible = 0;
    mCursor.enabled = 0;
    mCursor.frame = 0;
    mState = STATE_SETUP;
    mSubstate = ROUND_START;
    mRoundTimer = 0;
    mCardTimer = 0;
    mResultTimer = 0;
    mPairsFound = 0;
    mSelectedCount = 0;
    mUnusedCount = 0;
    mMisses = 0;
    i = 0;
    do {
        mSelectedValues[i] = 0;
        mSelectedCards[i] = 0;
        i++;
    } while (i < MEMORY_PAIR_SIZE);
    j = 0;
    do {
        mValueCounts[j] = 0;
        j++;
    } while (j < VALUE_NUM);
    mMessageVisible = 1;
    mInputSeen = 0;
}

void dScMgMemory_c::StateExit() {
    UpdateCards();
    if (mCardTimer)
        mCardTimer -= 1;
}

void dScMgMemory_c::StateResult() {
    (this->*sMemoryResultTable[mSubstate])();
}

void dScMgMemory_c::StateJudge() {
    UpdateCards();
    JudgePair();
    CheckFinished();
}

void dScMgMemory_c::StatePlay() {
    (this->*sMemoryRoundTable[mSubstate])();
    UpdateCards();
}

void dScMgMemory_c::StateSetup() {
    SetupDifficulty();
    ShuffleCards();
    FreeGfxSlotsById(MG_BANNER_NONE);
    mDealer.PlayIdle();
    mState = STATE_PLAY;
}

void dScMgMemory_c::SetupDifficulty() {
    mDifficulty = MEMORY_DIFFICULTY_EASY;
    mTargetPairs = MEMORY_PAIRS_EASY;
    int score = mHudScore;
    if (score >= MEMORY_HARD_SCORE) {
        mDifficulty = MEMORY_DIFFICULTY_HARD;
        mTargetPairs = MEMORY_PAIRS_HARD;
        return;
    }
    if (score >= MEMORY_MEDIUM_SCORE) {
        mDifficulty = 1;
        mTargetPairs = MEMORY_PAIRS_MEDIUM;
    }
}

void dScMgMemory_c::OnDealDone() {
    MgCoins_PlaceBet(mMaxMisses);
}

int dScMgMemory_c::CanEndState(int /* mode */) {
    if (mState == STATE_RESULT && mSubstate == RESULT_WAIT) {
        if (mDealer.IsIdle() == 0)
            return 0;
        mSubstate = RESULT_REWARD;
        FreeGfxSlotsById(MG_BANNER_NONE);
    }
    return mState == STATE_EXIT;
}

/* Slot 18: restarts the game, with up to three misses allowed from the meter. */

void dScMgMemory_c::StartRound(int /* arg */) {
    dScMgBase_c *scene;
    int missLimit;
    ResetGame();
    mState = STATE_SETUP;
    scene = gMgScene;
    missLimit = 0;
    if (scene != 0)
        missLimit = scene->mCredits;
    if (missLimit >= MEMORY_MAX_MISSES)
        missLimit = MEMORY_MAX_MISSES;
    ((void (*)(void *))MgCoins_Reset)(scene);
    gMgCoinsShowDelta = 1;
    mMaxMisses = (unsigned char)missLimit;
}

/* Slot 9. */
s32 dScMgMemory_c::Render() {
    Camera_InitDealerView(&mCamera);
    DrawCredits(MEMORY_CREDITS_X, MEMORY_CREDITS_Y, 0);
    MgCoins_Draw();
    DrawMessage();
    DrawCursor();
    DrawCards();
    mDealer.Draw();
    return 1;
}

/* Slot 6: runs the current state from the table, indexed by mState. */
s32 dScMgMemory_c::Behavior() {
    (this->*sMemoryStateTable[mState])();
    MgCoins_Update();
    mDealer.Update();
    return 1;
}

/* Slot 0. */
s32 dScMgMemory_c::InitResources() {
    void *tiles;
    void *palette;

    gMainScreenLayers = DISPLAY_LAYER_BG0 | DISPLAY_LAYER_OBJ;
    LoadCard2SubBg3(this);
    tiles = LoadFile(sMemoryCardNcgByLanguage[GetGameLanguage()]);
    palette = LoadFile(ASSET_D_2D_MG_CARD_NCL_BIN);
    DecompressLZ16(tiles, G2_GetOBJCharPtr());
    GX_LoadOBJPltt(palette, 0, MEMORY_OBJ_PLTT_BYTES);
    DecompressLZ16(tiles, G2S_GetOBJCharPtr());
    GXS_LoadOBJPltt(palette, 0, MEMORY_OBJ_PLTT_BYTES);
    Deallocate(tiles);
    Deallocate(palette);
    gSubScreenLayers = DISPLAY_LAYER_BG3 | DISPLAY_LAYER_OBJ;
    ResetGame();
    Camera_InitDealerView(&mCamera);
    if (mDealer.Load() == 0)
        return 0;
    mCredits = Mg_GetSavedRecord0();
    mCreditsShown = mCredits;
    mHudScore = Mg_GetSavedRecord1();
    MgCoins_Reset();
    gMgCoinsShowDelta = 1;
    mMaxMisses = MEMORY_MAX_MISSES;
    Mg_SetTopScreenYOffset(MEMORY_TOP_SCREEN_Y_OFFSET);
    Mg_PlaceBannersOnTopScreen();
    return 1;
}

/* `new` inlines the implicit constructor: the base chain, this class's
   vptr, then mDealer. */
dScMgMemory_c *dScMgMemory_c_classInit() {
    return new dScMgMemory_c;
}

/* Static-init globals (was the handwritten __sinit_ov006_021311c8 shard).
 * The sprite-pointer table plus the five PMF state tables plain-copied
 * from native member-pointer constants, in retail copy order: the permuted sprite
 * pointers, the five main states, the six round states, the four result
 * states, the seven card states, then the three player states. */
extern "C" OamAttr *sMgCardSprites[];

OamAttr *sMemoryCardSprites[15] = {
    sMgCardSprites[0],  sMgCardSprites[1],  sMgCardSprites[2],  sMgCardSprites[11],
    sMgCardSprites[12], sMgCardSprites[13], sMgCardSprites[14], sMgCardSprites[3],
    sMgCardSprites[4],  sMgCardSprites[5],  sMgCardSprites[6],  sMgCardSprites[9],
    sMgCardSprites[10], sMgCardSprites[7],  sMgCardSprites[8],
};
dScMgMemory_cState sMemoryStateTable[5] = {
    &dScMgMemory_c::StateSetup,  &dScMgMemory_c::StatePlay, &dScMgMemory_c::StateJudge,
    &dScMgMemory_c::StateResult, &dScMgMemory_c::StateExit,
};
dScMgMemory_cState sMemoryRoundTable[6] = {
    &dScMgMemory_c::RoundStart,    &dScMgMemory_c::RoundDealEasy, &dScMgMemory_c::RoundDealNormal,
    &dScMgMemory_c::RoundDealHard, &dScMgMemory_c::RoundWaitDeal, &dScMgMemory_c::RoundReveal,
};
dScMgMemory_cState sMemoryResultTable[4] = {
    &dScMgMemory_c::ResultWait,
    &dScMgMemory_c::ResultReward,
    &dScMgMemory_c::ResultTurnCards,
    &dScMgMemory_c::ResultFinish,
};
dScMgMemory_cCardState sMemoryCardTable[7] = {
    &dScMgMemory_c::CardMove,    &dScMgMemory_c::CardIdle, &dScMgMemory_c::CardSelect,
    &dScMgMemory_c::CardFlipUp,  &dScMgMemory_c::CardWait, &dScMgMemory_c::CardFlipDown,
    &dScMgMemory_c::CardFlyAway,
};
dScMgMemory_cPlayerState sMemoryPlayerTable[3] = {
    &dScMgMemory_c::PlayerDrop,
    &dScMgMemory_c::PlayerMove,
    &dScMgMemory_c::PlayerWait,
};

extern "C" BaseSpawnInfo<dScMgMemory_c> g_profile_MG_MEMORY = {dScMgMemory_c_classInit, 0x016a,
                                                               0x016a};

/* Twelve interleaved screen x/y pairs per difficulty. The flat indexing
 * in CardMove preserves the pinned compiler's measured address formation. */
extern "C" {
u16 sMemoryCardPositionsEasy[24] = {224, 160, 160, 160, 96,  160, 32,  160, 224, 136, 160, 136,
                                    96,  136, 32,  136, 224, 64,  160, 64,  96,  64,  32,  64};
u16 sMemoryCardPositionsNormal[24] = {200, 160, 136, 160, 224, 136, 176, 136, 128, 136, 80, 136,
                                      32,  136, 224, 64,  176, 64,  128, 64,  80,  64,  32, 64};
u16 sMemoryCardPositionsHard[24] = {209, 160, 155, 160, 101, 160, 47,  160, 209, 104, 155, 104,
                                    101, 104, 47,  104, 209, 48,  155, 48,  101, 48,  47,  48};
u16 *sMemoryCardPositionsPerDifficulty[3] = {sMemoryCardPositionsEasy, sMemoryCardPositionsNormal,
                                             sMemoryCardPositionsHard};
/* Frames0..4 are used by the flip handlers. The sixth stored value is
 * also24; its original purpose is unknown. */
u16 sMemoryFlipFrameTimes[6] = {8, 6, 4, 6, 24, 24};
int sMemoryCardNcgByLanguage[5] = {ASSET_D_2D_MG_CARD_NCG_BIN, ASSET_D_2D_MG_CARD_S_NCG_BIN,
                                   ASSET_D_2D_MG_CARD_F_NCG_BIN, ASSET_D_2D_MG_CARD_G_NCG_BIN,
                                   ASSET_D_2D_MG_CARD_I_NCG_BIN};
/* Seven card values, five flip frames each, indexed by value*5+frame. */
u16 sMemoryCardFrameSprites[35] = {0, 0, 0, 0, 0, 0,  1, 2, 4, 3, 0,  1,  2, 6, 5, 0,  1, 2,
                                   8, 7, 0, 1, 2, 10, 9, 0, 1, 2, 12, 11, 0, 1, 2, 14, 13};
}
