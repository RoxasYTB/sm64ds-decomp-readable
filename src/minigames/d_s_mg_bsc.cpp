//cpp
/* ov006/dScMgBSC_c -- the Lucky Stars card minigame, 20 functions.
 *
 * Functions run in REVERSE of ROM order; do not reorder.
 *
 * leftovers:
 *   - most data_ globals still have address-based names.
 */
/* Runtime asset handles resolved through the overlay 0 file table. */
enum d_s_mg_bsc_AssetId { ASSET_D_2D_MG_BIG_SMALL_NCL_BIN = 0x00b3 };

#include "dScMgBSC_c.h"

#define BSC_NUM_CARDS         2
#define BSC_NUM_VALUES        5   /* distinct card values dealt */
#define BSC_FLIP_FRAMES       3   /* flip frames before the value picks the face */
#define BSC_REVEAL_TICKS      4   /* frames per flip frame while revealing */
#define BSC_REVEAL_FRAMES     4   /* frame at which the reveal is complete */
#define BSC_OBJ_PLTT_BYTES    0x100
#define BSC_TOP_SCREEN_Y_OFFSET 0x20
#define BSC_CREDITS_X         0xc
#define BSC_CREDITS_Y         0xc
#define BSC_TALLY_X           0xe0
#define BSC_TALLY_Y           0x14
#define BSC_SCORE_PER_TIER    5   /* bet tier rises every 5 points of mHudScore ... */
#define BSC_MAX_TIER          3   /* ... up to this index */
#define BSC_APPROACH_RATE     0x800 /* ApproachAsymptoticMinStep rate and minimum step of the card moves */
#define BSC_APPROACH_MIN_STEP 0x200
#define BSC_CARD_Y            FX32_CONST(96) /* resting y of the cards, 20.12 */
#define BSC_CARD_OFF_X        FX32_CONST(64) /* cards leave to this x on the left */
#define BSC_TOUCH_HALF_W      0x10 /* a tap within this box (px) of a card picks it */
#define BSC_TOUCH_HALF_H      0x18
#define BSC_HALF_SECOND_FRAMES 30
#include "nitro/hw/registers.h"
#include "dScMgCard_c.h"
#include "types.h"
#include "decl_common.h"
#include "PlayerInput.h"
#include "math/Approach.h"
#include "math/CalcLib.h"
#include "LevelRng.h"
#include "nitro/gx/gx_load.h"
#include "nitro/gx/gx_bgcnt.h"
#include "SpawnInfo.h"
#include "OamAttr.h"
#include "sound_data.h"
#include "mg_limits.h"
#include "mg_banner_ids.h"

int sBscBigSmallNcgByLanguage[5] = {178, 180, 175, 176, 177};

/* Where the two dealt cards come to rest: x of each lane, fx32 (88.0 and
 * 168.0). */
int sBscLaneX[2] = {0x58000, 0xa8000};

/* Card sprites: two-OAM lists (the second record's attr3 0xffff ends each),
 * drawn through sBscCardSprites. */
OamAttr sBscCardSprite0[2] = {{0x00e8, 0x81f0, 0x0000, 0x0000},
                                  {0x4008, 0x81f0, 0x0080, 0xffff}};
OamAttr sBscCardSprite2[2] = {{0x80e8, 0x41fc, 0x101e, 0x0000},
                                  {0x8008, 0x01fc, 0x109e, 0xffff}};
OamAttr sBscCardSprite3[2] = {{0x80e8, 0x81f8, 0x100a, 0x0000},
                                  {0x0008, 0x41f8, 0x108a, 0xffff}};
OamAttr sBscCardSprite4[2] = {{0x00e8, 0x81f0, 0x1006, 0x0000},
                                  {0x4008, 0x81f0, 0x1086, 0xffff}};
OamAttr sBscCardSprite6[2] = {{0x00e8, 0x81f0, 0x100c, 0x0000},
                                  {0x4008, 0x81f0, 0x108c, 0xffff}};
OamAttr sBscCardSprite7[2] = {{0x80e8, 0x81f8, 0x1016, 0x0000},
                                  {0x0008, 0x41f8, 0x1096, 0xffff}};
OamAttr sBscCardSprite8[2] = {{0x00e8, 0x81f0, 0x1012, 0x0000},
                                  {0x4008, 0x81f0, 0x1092, 0xffff}};
OamAttr sBscCardSprite9[2] = {{0x80e8, 0x81f8, 0x101c, 0x0000},
                                  {0x0008, 0x41f8, 0x109c, 0xffff}};
OamAttr sBscCardSprite10[2] = {{0x00e8, 0x81f0, 0x1018, 0x0000},
                                  {0x4008, 0x81f0, 0x1098, 0xffff}};
OamAttr sBscCardSprite11[2] = {{0x80e8, 0x81f8, 0x10c4, 0x0000},
                                  {0x0008, 0x41f8, 0x1144, 0xffff}};
OamAttr sBscCardSprite5[2] = {{0x80e8, 0x81f8, 0x1010, 0x0000},
                                  {0x0008, 0x41f8, 0x1090, 0xffff}};
OamAttr sBscCardSprite12[2] = {{0x00e8, 0x81f0, 0x10c0, 0x0000},
                                  {0x4008, 0x81f0, 0x1140, 0xffff}};
OamAttr sBscCardSprite1[2] = {{0x80e8, 0x81f8, 0x0004, 0x0000},
                                  {0x0008, 0x41f8, 0x0084, 0xffff}};

/* Sprite list per card animation frame: frames 0..2 are the flip, then two
 * lists for each of the five card values (index frame + value * 2). */
OamAttr *sBscCardSprites[13] = {
    sBscCardSprite0, sBscCardSprite1, sBscCardSprite2, sBscCardSprite3,
    sBscCardSprite4, sBscCardSprite5, sBscCardSprite6, sBscCardSprite7,
    sBscCardSprite8, sBscCardSprite9, sBscCardSprite10, sBscCardSprite11,
    sBscCardSprite12,
};

/* The state table: one pointer-to-member per state, indexed by mState.
 * Declared outside extern "C" it still links by its plain name. */
typedef void (dScMgBSC_c::*StateHandler)();
extern StateHandler sBSCStateTable[];

extern "C" {
extern short gMgCoinsStatus;
extern int ApproachAsymptoticMinStep(int *ptr, int target, int rate, int limit, int step);
extern void Mg_ResumeSharedState(void);
extern int gMgCoinsInPlay;
extern void Mg_SubmitScore(int self);
extern void Mg_SetSharedState(int v);
extern void Mg_SaveRecordPair(int a, int b);
extern int sMgCoinsBetPlaced;
extern void FreeGfxSlotsById(int arg);
void Hud_RenderSprite(OamAttr *sprite, int x, int y, int a3, int a4);
extern unsigned char gMainScreenLayers;
extern int gFrameStep;
extern s32 GetGameLanguage(void);
extern u32 LoadCompressedFileAt(int fileID, void *target);
extern void *LoadFile(int handle);
}
extern void MgCoins_StartPayout(int x);
extern void MgCoins_StartLose(void);
extern void MgCoins_Reset(void);
void MgCoins_Update(void);
extern void LoadCard2SubBg3(void *);

/* Real C++ declarations for the engine calls below; the namespaces and the
 * reference parameter are what give the ROM's mangled names. */
namespace Sound {
void PlayBank2_2D(u32 id);
}

/* Moves value toward target by step; nonzero once it gets there. */

/* `new` inlines the implicit constructor: the base chain, this class's
   vptr, then mDealer and mCardPos in declaration order. */
void *dScMgBSC_c_classInit() {
    return new dScMgBSC_c;
}

BaseSpawnInfo<void> g_profile_MG_BS_CARD = {dScMgBSC_c_classInit, 0x184, 0x184};

/* Slot 0, and the key function: the destructor is inline in the header, so
 * this is the first virtual defined out of line, and defining it here emits
 * the vtable and the D1 and D0 pair. The last call dispatches virtually
 * (mwcc does not devirtualize it). */
s32 dScMgBSC_c::InitResources() {
    void *paletteData;
    gMainScreenLayers = DISPLAY_LAYER_BG0 | DISPLAY_LAYER_OBJ;
    LoadCard2SubBg3(this);
    LoadCompressedFileAt(sBscBigSmallNcgByLanguage[GetGameLanguage()], G2S_GetOBJCharPtr());
    paletteData = LoadFile(ASSET_D_2D_MG_BIG_SMALL_NCL_BIN);
    GXS_LoadOBJPltt(paletteData, 0, BSC_OBJ_PLTT_BYTES);
    Deallocate(paletteData);
    Camera_InitDealerView(&mCamera);
    if (mDealer.Load() == 0)
        return 0;
    Mg_SetTopScreenYOffset(BSC_TOP_SCREEN_Y_OFFSET);
    Mg_PlaceBannersOnTopScreen();
    gFrameStep = 1;
    mCredits = Mg_GetSavedRecord0();
    mCreditsShown = mCredits;
    this->StartRound(MG_STATE_RETRY_PROMPT);
    return 1;
}

/* Slot 6: runs the current state from the table. */
s32 dScMgBSC_c::Behavior() {
    (this->*sBSCStateTable[mState])();
    MgCoins_Update();
    mDealer.Update();
    return 1;
}

/* Slot 9. Card positions are 20.12 fixed point. Sprite frames 0 to 2 are
 * the flip; from frame 3 the card's value picks the face. */
s32 dScMgBSC_c::Render() {
    int cardIndex;

    Camera_InitDealerView(&mCamera);
    if (mState >= STATE_WAIT_DEAL) {
        for (cardIndex = 0; cardIndex < BSC_NUM_CARDS; cardIndex++) {
            if (mCardFrame[cardIndex] < BSC_FLIP_FRAMES) {
                Hud_RenderSprite(sBscCardSprites[mCardFrame[cardIndex]],
                                 mCardPos[cardIndex].x >> 12, mCardPos[cardIndex].y >> 12, -1, -1);
            } else {
                Hud_RenderSprite(sBscCardSprites[mCardFrame[cardIndex] + mCardValue[cardIndex] * 2],
                                 mCardPos[cardIndex].x >> 12, mCardPos[cardIndex].y >> 12, -1, -1);
            }
        }
    }
    MgCoins_Draw();
    DrawCredits(BSC_CREDITS_X, BSC_CREDITS_Y, 0);
    DrawScoreTally(BSC_TALLY_X, BSC_TALLY_Y, 1);
    mDealer.Draw();
    return 1;
}

/* Slot 18. Mode 3 reads the meter score into mHudScore and posts it; every
   mode then restarts the state machine. The redundant `!= 4 && != 5`
   compares are in the ROM and must stay. */
void dScMgBSC_c::StartRound(int mode) {
    if (mode != MG_STATE_WIN && mode != MG_STATE_LOSE && mode == MG_STATE_RETRY_PROMPT) {
        mHudScore = Mg_GetSavedRecord1();
        Mg_SubmitScore(mHudScore);
    }
    MgCoins_Reset();
    gMgCoinsShowDelta = 1;
    mState = STATE_DEAL_CARDS;
}

/* Slot 19. In state 13, once the table's reaction has finished, mode 4
   moves to state 9 and mode 5 to state 10. When the round has settled
   (state 12, with gMgCoinsStatus set) the final scores go to the
   meter. */
s32 dScMgBSC_c::CanEndState(int mode) {
    int state;
    if (mState == STATE_WAIT_RESULT) {
        if (mDealer.IsIdle() != 0) {
            if (mode == MG_STATE_WIN) {
                FreeGfxSlotsById(MG_BANNER_NONE);
                mState = STATE_WAIT_WIN;
            } else if (mode == MG_STATE_LOSE) {
                FreeGfxSlotsById(MG_BANNER_NONE);
                mState = STATE_WAIT_LOSE;
            }
        } else {
            return 0;
        }
    }
    state = mState;
    if (state < STATE_WAIT_COINS || gMgCoinsStatus != 1)
        return 0;
    if (state == STATE_WAIT_COINS && gMgCoinsStatus == 1)
        Mg_SaveRecordPair(mCredits, mHudScore);
    return 1;
}

/* Slot 21: raises the bet to one of four tiers from mHudScore / 5,
   capped at tier 3. */
void dScMgBSC_c::OnDealDone() {
    int score = mHudScore;
    u32 tier = score / BSC_SCORE_PER_TIER;
    if (tier > BSC_MAX_TIER) {
        tier = BSC_MAX_TIER;
    }
    MgCoins_RaiseBet(tier + 1);
}

/* State 0: deals two cards with distinct random values out of five
 * (valueUsed marks the values taken), starts the deal animation and the
 * prompt, and moves to StateWaitDeal. */
void dScMgBSC_c::StateDealCards() {
    unsigned char valueUsed[BSC_NUM_VALUES];
    int valueIndex;
    int cardIndex;
    unsigned char cardValue;

    for (valueIndex = 0; valueIndex < BSC_NUM_VALUES; valueIndex++)
        valueUsed[valueIndex] = 0;

    for (cardIndex = 0; cardIndex < BSC_NUM_CARDS; cardIndex++) {
        mCardPos[cardIndex].x = FX32_CONST(128);
        mCardPos[cardIndex].y = -FX32_CONST(64);
        cardValue = ((unsigned int)RandomIntInternal(&gActorRng.value) >> 16) % BSC_NUM_VALUES;
        for (;;) {
            if (valueUsed[cardValue] == 0) {
                mCardValue[cardIndex] = cardValue;
                valueUsed[cardValue] = 1;
                break;
            }
            cardValue++;
            cardValue %= BSC_NUM_VALUES;
        }
        mCardFrame[cardIndex] = 0;
    }

    mOtherCard = 0;
    mChosenCard = 1;
    mCardsDealt = 0;
    mDealer.StartShuffle(3 /* shuffle rounds */, BSC_NUM_CARDS /* cards dealt */, &mCardsDealt);

    if (mPromptBlinkCount == 0) {
        mPromptEnabled = 1;
        mPromptBlinkCount = 1;
        mPromptBlinkTimer = 0;
    }

    mState += 1;
}

/* State 1: slides each card to its lane (x toward
 * sBscLaneX, y toward 0x60000). The dealer animation increments
 * mCardsDealt as cards are dealt; the loop reloads that count each pass.
 * Moves on once both cards are in place. */
void dScMgBSC_c::StateWaitDeal() {
    int cardIndex;
    int cardsArrived;
    int xReached;

    cardsArrived = 0;
    for (cardIndex = 0; cardIndex < mCardsDealt; cardIndex++) {
        if (ApproachAsymptoticMinStep(&mCardPos[cardIndex].x, sBscLaneX[cardIndex], BSC_APPROACH_RATE, FX32_CONST(16),
                                   BSC_APPROACH_MIN_STEP) == 0)
            xReached = 1;
        else
            xReached = 0;

        if (ApproachAsymptoticMinStep(&mCardPos[cardIndex].y, BSC_CARD_Y, BSC_APPROACH_RATE, FX32_CONST(16), BSC_APPROACH_MIN_STEP) == 0) {
            if (xReached != 0)
                cardsArrived++;
        }
    }

    if (cardsArrived < BSC_NUM_CARDS)
        return;
    mState++;
}

/* State 2: waits for a touch within 16 pixels of a lane's x and 24 of y
 * 0x60. The touched card becomes mChosenCard and the machine moves on. */
void dScMgBSC_c::StateChooseCard() {
    unsigned int playerSlot = gActivePlayerSlot;
    int touchPressed = 0;
    int lane;
    if (gTouchInfo[playerSlot].held != 0) {
        if (gTouchInfo[playerSlot].edge != 0)
            touchPressed = 1;
    }
    if (touchPressed == 0)
        return;
    for (lane = 0; lane < BSC_NUM_CARDS; lane++) {
        int dx = gTouchInfo[gActivePlayerSlot].x - (sBscLaneX[lane] >> 12);
        int dy = gTouchInfo[gActivePlayerSlot].y - (BSC_CARD_Y >> 12);
        if (dx < -BSC_TOUCH_HALF_W)
            continue;
        if (dx > BSC_TOUCH_HALF_W)
            continue;
        if (dy < -BSC_TOUCH_HALF_H)
            continue;
        if (dy > BSC_TOUCH_HALF_H)
            continue;
        mChosenCard = lane;
        mOtherCard = lane ^ 1;
        mRevealTick = 0;
        mState += 1;
        sMgCoinsBetPlaced = 1;
        Sound::PlayBank2_2D(NCS_SE_MGM_C_TOUCH);
    }
}

/* State 3: moves the chosen card down and the other up, then primes the
 * 30-frame timer. */
void dScMgBSC_c::StateMoveCards() {
    int chosenArrived = ApproachLinear(mCardPos[mChosenCard].y, FX32_CONST(144), FX32_CONST(4)) & 1;
    int otherArrived = ApproachLinear(mCardPos[mOtherCard].y, FX32_CONST(48), FX32_CONST(4)) & 1;

    if (chosenArrived == 0)
        return;
    if (otherArrived == 0)
        return;

    mStateTimer = BSC_HALF_SECOND_FRAMES;
    mState += 1;
}

/* State 4: waits out the timer, then plays the move sound. */
void dScMgBSC_c::StateWaitMove() {
    mStateTimer = mStateTimer - 1;
    if (mStateTimer > 0)
        return;
    Sound::PlayBank2_2D(NCS_SE_MGM_C_TURN_LS);
    mState = mState + 1;
}

/* State 5: flips both cards, one frame every four ticks, until the other
 * card is face up. Then settles the stakes: the higher card wins, which
 * adds twice gMgCoinsInPlay to mCredits and one to the score; a loss
 * takes one away. */
void dScMgBSC_c::StateRevealCards() {
    int cardIndex;
    mRevealTick += 1;
    if (mRevealTick < BSC_REVEAL_TICKS)
        return;
    mRevealTick = 0;
    for (cardIndex = 0; cardIndex < BSC_NUM_CARDS; cardIndex++)
        mCardFrame[cardIndex] += 1;
    if (mCardFrame[mOtherCard] < BSC_REVEAL_FRAMES)
        return;
    mStateTimer = BSC_HALF_SECOND_FRAMES;
    mState += 1;
    mPromptEnabled = 0;
    {
        u8 chosenValue = mCardValue[mChosenCard];
        u8 otherValue = mCardValue[mOtherCard];
        int credits = mCredits;
        int score = mHudScore;
        if (chosenValue > otherValue) {
            credits += gMgCoinsInPlay * 2;
            score = score + 1;
        } else {
            score = score - 1;
        }
        Mg_SaveRecordPair(credits, score);
    }
}

/* State 6: 30 frames after the flip, bumps the score (capped at 9999) and
 * the best score on a win, plays jingle 4 or 5, queues the table's win or
 * loss reaction, and parks in state 13. The bump goes through a pointer on
 * purpose: the ROM takes the member's address first. */
void dScMgBSC_c::StateJudgeCards() {
    int *score;

    mStateTimer = mStateTimer - 1;
    if (mStateTimer > 0)
        return;

    if (mCardValue[mChosenCard] > mCardValue[mOtherCard]) {
        if (mHudScore < MG_COUNTER_MAX) {
            score = &mHudScore;
            *score = *score + 1;
        }
        if (mHudScore > mBestHudScore)
            mBestHudScore = mHudScore;
        Mg_SubmitScore(mHudScore);
        Mg_SetSharedState(MG_STATE_WIN);
        mDealer.PlayWin();
        mState = STATE_WAIT_RESULT;
    } else {
        if (mHudScore > 0) {
            score = &mHudScore;
            *score = *score - 1;
        }
        Mg_SetSharedState(MG_STATE_LOSE);
        mDealer.PlayLose();
        mState = STATE_WAIT_RESULT;
    }
}

/* States 7 and 8: queue the table's win or loss reaction. Nothing in this
 * file sets state 7 or 8; StateJudgeCards does the same work inline. */
void dScMgBSC_c::StateTableReaction() {
    if (mState == STATE_WIN_REACTION) {
        mDealer.PlayWin();
        mState = STATE_WAIT_WIN;
    } else {
        mDealer.PlayLose();
        mState = STATE_WAIT_LOSE;
    }
}

/* States 9 and 10: wait for the table's reaction to finish, then pay out
 * a win (state 12) or play the loss sting and gather the cards (state 11). */
void dScMgBSC_c::StateWaitTable() {
    if (mDealer.IsIdle() == 0)
        return;
    if (mState == STATE_WAIT_WIN) {
        MgCoins_StartPayout(gMgCoinsInPlay << 1);
        mState = STATE_WAIT_COINS;
    } else {
        MgCoins_StartLose();
        mState = STATE_RETURN_CARDS;
    }
}

/* State 11, while gMgCoinsStatus is set: if the credits are spent,
 * first walks both cards back to the deck (mCardsDealt re-read every pass,
 * as in StateWaitDeal). Then refreshes the meter and settles in state 12. */
void dScMgBSC_c::StateReturnCards() {
    int cardsReturned;
    int cardIndex;
    Vector2 *cardPos;

    if (gMgCoinsStatus != 1) {
        return;
    }
    if (mCredits <= 0) {
        cardsReturned = 0;
        cardIndex = 0;
        if (mCardsDealt > 0) {
            cardPos = &mCardPos[0];
            do {
                if (ApproachAsymptoticMinStep((int *)cardPos, -BSC_CARD_OFF_X, BSC_APPROACH_RATE, FX32_CONST(12), BSC_APPROACH_MIN_STEP) == 0) {
                    cardsReturned++;
                }
                cardIndex++;
                cardPos++;
            } while (cardIndex < mCardsDealt);
        }
        if (cardsReturned < BSC_NUM_CARDS) {
            return;
        }
    }
    Mg_ResumeSharedState();
    mState = STATE_WAIT_COINS;
}

/* States 12 and 13: at rest. */
void dScMgBSC_c::StateDone() {}

/* D1 and D0 are not written out: the vtable InitResources emits pulls them
 * in, in ROM order. Written out of line, D0 would come out first. */

/* Static-init globals (was the handwritten __sinit_ov006_0213326c shard).
 * mwccarm emits each &dScMgBSC_c:: initializer as its own {fn, 0} .data
 * constant, and the static initializer copies them into the table in
 * retail copy order. */
StateHandler sBSCStateTable[14] = {
    &dScMgBSC_c::StateDealCards,  &dScMgBSC_c::StateWaitDeal,      &dScMgBSC_c::StateChooseCard,
    &dScMgBSC_c::StateMoveCards,  &dScMgBSC_c::StateWaitMove,      &dScMgBSC_c::StateRevealCards,
    &dScMgBSC_c::StateJudgeCards, &dScMgBSC_c::StateTableReaction, &dScMgBSC_c::StateTableReaction,
    &dScMgBSC_c::StateWaitTable,  &dScMgBSC_c::StateWaitTable,     &dScMgBSC_c::StateReturnCards,
    &dScMgBSC_c::StateDone,       &dScMgBSC_c::StateDone,
};
