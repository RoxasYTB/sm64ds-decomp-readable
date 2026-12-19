enum d_s_mg_bsc_AssetId { ASSET_D_2D_MG_BIG_SMALL_NCL_BIN = 0x00b3 };

#include "minigame/lucky_stars.h"

#define BSC_NUM_CARDS         2
#define BSC_NUM_VALUES        5
#define BSC_FLIP_FRAMES       3
#define BSC_REVEAL_TICKS      4
#define BSC_REVEAL_FRAMES     4
#define BSC_OBJ_PLTT_BYTES    0x100
#define BSC_TOP_SCREEN_Y_OFFSET 0x20
#define BSC_CREDITS_X         0xc
#define BSC_CREDITS_Y         0xc
#define BSC_TALLY_X           0xe0
#define BSC_TALLY_Y           0x14
#define BSC_SCORE_PER_TIER    5
#define BSC_MAX_TIER          3
#define BSC_APPROACH_RATE     0x800
#define BSC_APPROACH_MIN_STEP 0x200
#define BSC_CARD_Y            FX32_CONST(96)
#define BSC_CARD_OFF_X        FX32_CONST(64)
#define BSC_TOUCH_HALF_W      0x10
#define BSC_TOUCH_HALF_H      0x18
#define BSC_HALF_SECOND_FRAMES 30
#include "nitro/hw/io_registers.h"
#include "minigame/picture_poker.h"
#include "base_types.h"
#include "game/game_decls.h"
#include "game/player/player_controls.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "engine/math/course_random.h"
#include "nitro/gx/gx_vram_load.h"
#include "nitro/gx/gx_background_control.h"
#include "game/actor/spawn_params.h"
#include "engine/render/sprite_attributes.h"
#include "audio/sound_ids.h"
#include "minigame/minigame_limits.h"
#include "minigame/minigame_banner_ids.h"

int sBscBigSmallNcgByLanguage[5] = {178, 180, 175, 176, 177};

int sBscLaneX[2] = {0x58000, 0xa8000};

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

OamAttr *sBscCardSprites[13] = {
    sBscCardSprite0, sBscCardSprite1, sBscCardSprite2, sBscCardSprite3,
    sBscCardSprite4, sBscCardSprite5, sBscCardSprite6, sBscCardSprite7,
    sBscCardSprite8, sBscCardSprite9, sBscCardSprite10, sBscCardSprite11,
    sBscCardSprite12,
};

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

namespace Sound {
void PlayBank2_2D(u32 id);
}

void *dScMgBSC_c_classInit() {
    return new dScMgBSC_c;
}

BaseSpawnInfo<void> g_profile_MG_BS_CARD = {dScMgBSC_c_classInit, 0x184, 0x184};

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

s32 dScMgBSC_c::Behavior() {
    (this->*sBSCStateTable[mState])();
    MgCoins_Update();
    mDealer.Update();
    return 1;
}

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

void dScMgBSC_c::StartRound(int mode) {
    if (mode != MG_STATE_WIN && mode != MG_STATE_LOSE && mode == MG_STATE_RETRY_PROMPT) {
        mHudScore = Mg_GetSavedRecord1();
        Mg_SubmitScore(mHudScore);
    }
    MgCoins_Reset();
    gMgCoinsShowDelta = 1;
    mState = STATE_DEAL_CARDS;
}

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

void dScMgBSC_c::OnDealDone() {
    int score = mHudScore;
    u32 tier = score / BSC_SCORE_PER_TIER;
    if (tier > BSC_MAX_TIER) {
        tier = BSC_MAX_TIER;
    }
    MgCoins_RaiseBet(tier + 1);
}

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
    mDealer.StartShuffle(3 , BSC_NUM_CARDS , &mCardsDealt);

    if (mPromptBlinkCount == 0) {
        mPromptEnabled = 1;
        mPromptBlinkCount = 1;
        mPromptBlinkTimer = 0;
    }

    mState += 1;
}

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

void dScMgBSC_c::StateWaitMove() {
    mStateTimer = mStateTimer - 1;
    if (mStateTimer > 0)
        return;
    Sound::PlayBank2_2D(NCS_SE_MGM_C_TURN_LS);
    mState = mState + 1;
}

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

void dScMgBSC_c::StateTableReaction() {
    if (mState == STATE_WIN_REACTION) {
        mDealer.PlayWin();
        mState = STATE_WAIT_WIN;
    } else {
        mDealer.PlayLose();
        mState = STATE_WAIT_LOSE;
    }
}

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

void dScMgBSC_c::StateDone() {}

StateHandler sBSCStateTable[14] = {
    &dScMgBSC_c::StateDealCards,  &dScMgBSC_c::StateWaitDeal,      &dScMgBSC_c::StateChooseCard,
    &dScMgBSC_c::StateMoveCards,  &dScMgBSC_c::StateWaitMove,      &dScMgBSC_c::StateRevealCards,
    &dScMgBSC_c::StateJudgeCards, &dScMgBSC_c::StateTableReaction, &dScMgBSC_c::StateTableReaction,
    &dScMgBSC_c::StateWaitTable,  &dScMgBSC_c::StateWaitTable,     &dScMgBSC_c::StateReturnCards,
    &dScMgBSC_c::StateDone,       &dScMgBSC_c::StateDone,
};
