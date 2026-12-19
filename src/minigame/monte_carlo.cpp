enum d_s_mg_m_carlo_AssetId { ASSET_D_2D_MG_CARD_NCL_BIN = 0x00bb };

#define MCARLO_BOARD_COLS   5
#define MCARLO_BOARD_CARDS  20
#define MCARLO_NUM_FACES    8
#define MCARLO_DECK_CARDS   80
#define MCARLO_CARD_STEP_X  32
#define MCARLO_BOARD_LEFT   0x30
#define MCARLO_ROW_STEP_Y   0x30
#define MCARLO_BOARD_ROWS   4
#define MCARLO_TOP_SCREEN_Y_OFFSET 0x20
#define MCARLO_OBJ_PLTT_BYTES 0x100
#define MCARLO_FLIP_DELAY_FRAMES 16
#define MCARLO_HALF_SECOND_FRAMES 30
#define MCARLO_REVEAL_FROM  10
#define MCARLO_REVEAL_TO    18
#define MCARLO_REVEAL_COUNT 2
#define MCARLO_CREDITS_X    0xc
#define MCARLO_CREDITS_Y    0xc
#define MCARLO_TALLY_X      0xe0
#define MCARLO_TALLY_Y      0x14
#define MCARLO_DECK_X       0xe8
#define MCARLO_DECK_NUMBER_Y 0x28
#define MCARLO_DECK_ICON_Y  0x18
#define MCARLO_DECK_PILE_X  0x70
#define MCARLO_DEAL_SPEED   0x124
#define MCARLO_ADJACENT     2
#define MCARLO_TOUCH_X_MIN  7
#define MCARLO_TOUCH_X_END  0x28
#define MCARLO_TOUCH_Y_END  0x31
#define MCARLO_PAIR_DELAY_FRAMES 32
#define MCARLO_BLINK_BIT    8
#define MCARLO_FLIP_FRAMES  5
#define MCARLO_SPRITE_CENTER 24
#define MCARLO_MEDIUM_STARS 5
#define MCARLO_HARD_STARS   10

#include "minigame/monte_carlo.h"
#include "nitro/hw/io_registers.h"
#include "base_types.h"
#include "game/game_decls.h"
#include "minigame/picture_poker.h"
#include "game/player/player_controls.h"
#include "audio/sound_player.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "engine/math/course_random.h"
#include "nitro/gx/gx_vram_load.h"
#include "nitro/gx/gx_background_control.h"
#include "engine/math/vector_2d.h"
#include "audio/sound_ids.h"
#include "minigame/minigame_limits.h"
#include "minigame/minigame_banner_ids.h"
extern "C" void FreeGfxSlotsById(int);
extern "C" void Hud_RenderSprite(OamAttr *attr, int, int, int, int);
extern "C" s32 GetGameLanguage(void);
void MgCoins_Reset(void);
void MgCoins_Update(void);
void MgCoins_Draw(void);
void MgCoins_StartPayout(int);

enum CardState {
    CARD_WAITING = 0,
    CARD_ENTERING = 1,
    CARD_IDLE = 2,
    CARD_SELECTED = 3,
    CARD_MOVING = 4,
    CARD_LEAVING = 5
};

extern dMgMCarloCardObj_c *sMCarloFirstPick;
extern dMgMCarloCardObj_c *sMCarloCards;
extern dMgMCarloCardObj_c *sMCarloCardsTail;
extern dMgMCarloCardObj_c *sMCarloSecondPick;
extern short sMCarloBoardDelay[];

extern int sMCarloCardTotal;

extern int sMCarloDealProgress;

extern int sMCarloCardsMoving;

extern int sMCarloCols;

extern int sMCarloRows;

extern int sMCarloPayout;

extern int sMCarloDeckSize;

int sMCarloFaceCounts[8] = {
    10, 10, 10, 10, 10, 10, 10, 10,
};
extern int gGlobalTimer;

unsigned short sMCarloCardFrameSprites[46] = {
    0,  0, 0, 0, 0, 0,  1,  2, 4, 3, 0,  1,  2, 6, 5, 0,  1,  2, 8, 7, 0,  1,  2,
    10, 9, 0, 1, 2, 12, 11, 0, 1, 2, 14, 13, 0, 1, 2, 16, 15, 0, 1, 2, 18, 17, 0,
};

extern OamAttr *sMgCardSprites[];

extern OamAttr *sMCarloCardSprites[];
extern int sMgCoinsBetPlaced;

extern "C" {
void MgCoins_Draw(void);
}
extern "C" void Dealer_Draw(void *self);
int Dealer_IsIdle(Dealer *dealer);
extern "C" {
void MgCoins_Update(void);
}
void Dealer_StartShuffle(Dealer *dealer, int unused, short count, s16 *counter);
extern "C" {
void MgCoins_Reset(void);

void MgCoins_StartPayout(int count);
}

extern unsigned short gMgCoinsStatus;
void LoadCard2SubBg3(void *);
extern "C" {
extern void *LoadFile(int handle);

extern void DecompressLZ16(void *src, void *dst);
}
extern "C" int Dealer_Load(char *c);

extern unsigned char gMainScreenLayers;

extern unsigned char gSubScreenLayers;

dMgMCarloCardObj_c::dMgMCarloCardObj_c() : mPrev(0), mNext(0) {}

void *dScMgMCarlo_c_classInit() {
    return new dScMgMCarlo_c;
}

s32 dScMgMCarlo_c::InitResources() {
    void *tileData;
    void *paletteData;

    Mg_SetTopScreenYOffset(MCARLO_TOP_SCREEN_Y_OFFSET);
    LoadCard2SubBg3(this);
    tileData = LoadFile(sMCarloCardNcgByLanguage[GetGameLanguage()]);
    paletteData = LoadFile(ASSET_D_2D_MG_CARD_NCL_BIN);
    DecompressLZ16(tileData, G2S_GetOBJCharPtr());
    GXS_LoadOBJPltt(paletteData, 0, MCARLO_OBJ_PLTT_BYTES);
    Deallocate(tileData);
    Deallocate(paletteData);

    gMainScreenLayers = DISPLAY_LAYER_BG0 | DISPLAY_LAYER_OBJ;
    gSubScreenLayers = DISPLAY_LAYER_BG3 | DISPLAY_LAYER_OBJ;
    G2_SetBG0Priority(1);
    G2S_SetBG1Priority(0);
    Camera_InitDealerView(&mCamera);
    if (mDealer.Load() == 0)
        return 0;

    Mg_PlaceBannersOnTopScreen();
    mCredits = Mg_GetSavedRecord0();
    mCreditsShown = mCredits;
    {
        int score = Mg_GetSavedRecord1();
        if (gMgScene != 0)
            gMgScene->mHudScore = score;
    }
    StartRound(-1);
    this->mRoundTimer = 0;
    return 1;
}

void dScMgMCarlo_c::StartRound(int arg) {
    SetupBoard(mArray);
    sMCarloPickAllowed = 0;
    mRoundProgress = 0;
    mDealer.mReserved = 1;
    mDealer.StartShuffle(4 , 4 , &mRoundProgress);
    mDealer.mHand = 1;
    mRoundTimer = 0;
    mRoundState = STATE_START_PROMPT;
    MgCoins_Reset();
    gMgCoinsShowDelta = 1;
}

int dScMgMCarlo_c::CanEndState(int mode) {
    switch (mRoundState) {
    case STATE_FREE_GFX:
        FreeGfxSlotsById(MG_BANNER_NONE);
        mRoundState += 1;
        break;
    case STATE_WAIT_DEALER:
        if (mDealer.IsIdle() != 0) {
            int dealt = sMCarloCardTotal;
            if (dealt != 0) {
                MgCoins_StartSpend(dealt);
                mRoundTimer = -1;
            } else {
                MgCoins_StartPayout(sMCarloPayout);
            }
            mRoundProgress = 0;
            mRoundState += 1;
        }
        break;
    case STATE_HIDE_CARDS: {
        dMgMCarloCardObj_c *head = sMCarloCards;
        if (head != 0 && head->mVisible != 0) {
            if (ApproachLinear2(mRoundTimer, 0, 1) != 0) {
                dMgMCarloCardObj_c *card;
                int cardIndex;
                int hiddenCards;
                mRoundTimer = MCARLO_FLIP_DELAY_FRAMES;
                hiddenCards = mRoundProgress;
                card = sMCarloCardsTail;
                for (cardIndex = 0; cardIndex < hiddenCards; cardIndex++) {
                    if (card == 0)
                        break;
                    card = card->mPrev;
                }
                if (card != 0)
                    card->mVisible = 0;
                mRoundProgress += 1;
            }
        } else {
            if (gMgCoinsStatus <= 1)
                mRoundState += 1;
        }
        break;
    }
    case STATE_FLIP_CARDS: {
        dScMgBase_c *active = gMgScene;
        if ((active != 0 ? active->mCredits : 0) != 0)
            return 1;
        dScMgMCarlo_c::FlipDealtCards();
        mRoundTimer = MCARLO_HALF_SECOND_FRAMES;
        mRoundState += 1;
        break;
    }
    case STATE_EXIT_DELAY:
        if (ApproachLinear2(mRoundTimer, 0, 1) != 0)
            return 1;
        break;
    }
    return 0;
}

static inline int HasSelectedPair() {
    return sMCarloFirstPick != 0 && sMCarloSecondPick != 0;
}

s32 dScMgMCarlo_c::Behavior() {
    switch (mRoundState) {
    case STATE_START_PROMPT:
        mRoundState++;
        if (mPromptBlinkCount == 0) {
            mPromptEnabled = 1;
            mPromptBlinkCount = 1;
            mPromptBlinkTimer = 0;
        }
    case STATE_INITIAL_DEAL:
        sMCarloDealProgress = mRoundProgress * MCARLO_BOARD_COLS << 12;
        if (mRoundProgress == MCARLO_BOARD_ROWS) {
            if (dScMgMCarlo_c::BoardBusy() == 0) {
                mRoundProgress = 0;
                mRoundState++;
            }
        }
        break;
    case STATE_PLAY:
        if (dScMgMCarlo_c::BoardReady() == 0) {
            int visibleCards;
            if (sMCarloPickAllowed == 1)
                sMCarloPickAllowed = 0;
            visibleCards = sMCarloDealProgress >> 12;
            if (sMCarloDeckSize != 0 && visibleCards > MCARLO_REVEAL_FROM && visibleCards <= MCARLO_REVEAL_TO &&
                mDealer.IsIdle() != 0) {
                mRoundProgress = 0;
                mDealer.mReserved = 0;
                mDealer.StartReveal(MCARLO_REVEAL_COUNT, &mRoundProgress);
                if (sMCarloDeckSize == MCARLO_REVEAL_COUNT)
                    mDealer.mHand = 0;
            } else {
                int revealLimit = mRoundProgress + MCARLO_REVEAL_TO;
                if (visibleCards >= revealLimit) {
                    if (!HasSelectedPair())
                        sMCarloDealProgress = revealLimit << 12;
                }
            }
        } else {
            if (sMCarloPickAllowed == 0) {
                if (dScMgMCarlo_c::HasRemovablePair() != 0) {
                    sMCarloPickAllowed = 1;
                } else {
                    if (sMCarloCardTotal != 0) {
                        if (mDealer.mHand == 1) {
                            mDealer.mHand = 0;
                        } else if (mDealer.IsIdleAtRest() != 0) {
                            {
                                dScMgBase_c *active = gMgScene;
                                if (active != 0) {
                                    if (active->mHudScore > 0)
                                        active->mHudScore = active->mHudScore - 1;
                                }
                            }
                            mDealer.PlayLose();
                            Mg_SetSharedState(MG_STATE_LOSE);
                            {
                                int dealt = sMCarloCardTotal;
                                dScMgBase_c *active = gMgScene;
                                int creditsLeft = ((active != 0) ? active->mCredits : 0) - dealt;
                                int score = (active != 0) ? active->mHudScore : 0;
                                Mg_SaveRecordPair(creditsLeft, score);
                            }
                            mPromptEnabled = 0;
                            mRoundState++;
                        }
                    } else {
                        {
                            dScMgBase_c *active = gMgScene;
                            if (active != 0) {
                                if (active->mHudScore < MG_COUNTER_MAX)
                                    active->mHudScore = active->mHudScore + 1;
                                if (active->mHudScore > active->mBestHudScore)
                                    active->mBestHudScore = active->mHudScore;
                            }
                        }
                        Mg_SubmitScore(mHudScore);
                        mDealer.PlayWin();
                        Mg_SetSharedState(MG_STATE_WIN);
                        {
                            dScMgBase_c *active = gMgScene;
                            int credits = (active != 0) ? active->mCredits : 0;
                            Mg_SaveRecordPair(sMCarloPayout + credits,
                                              (active != 0) ? active->mHudScore : 0);
                        }
                        mPromptEnabled = 0;
                        mRoundState++;
                    }
                    sMCarloPickAllowed = 0;
                }
            }
        }
        break;
    }

    MgCoins_Update();
    mDealer.Update();
    dScMgMCarlo_c::UpdateBoard();
    return 1;
}

s32 dScMgMCarlo_c::Render() {
    Camera_InitDealerView(&mCamera);
    DrawCredits(MCARLO_CREDITS_X, MCARLO_CREDITS_Y, 0);
    MgCoins_Draw();
    DrawScoreTally(MCARLO_TALLY_X, MCARLO_TALLY_Y, 1);

    {
        dMgMCarloCardObj_c *card = sMCarloCardsTail;
        int cardIndex = 0;
        for (;;) {
            if (card == 0)
                break;
            if (card->mStep.y > 0)
                card->Render();
            cardIndex++;
            card = card->mPrev;
            if (cardIndex >= MCARLO_BOARD_CARDS)
                break;
        }
    }
    {
        int cardIndex = 0;
        dMgMCarloCardObj_c *card = sMCarloCardsTail;
        for (;;) {
            if (card == 0)
                break;
            if (card->mStep.y == 0)
                card->Render();
            cardIndex++;
            card = card->mPrev;
            if (cardIndex >= MCARLO_BOARD_CARDS)
                break;
        }
    }
    RenderHud();
    mDealer.Draw();
    return 1;
}

void dScMgMCarlo_c::RenderHud(void) {
    int deck = sMCarloDeckSize;
    if (deck == 0)
        return;
    Mg_DrawNumber(MCARLO_DECK_X, MCARLO_DECK_NUMBER_Y, deck, -1, -1, 0, 0);
    Hud_RenderSprite(sMCarloHudSprite, MCARLO_DECK_X, MCARLO_DECK_ICON_Y, -1, -1);
}

void dMgMCarloCardObj_c::Init(int slot) {
    mSlot = (short)slot;
    if (slot >= MCARLO_BOARD_CARDS) {
        mDealDelay = 1;
    } else {
        mDealDelay = (short)((slot % MCARLO_BOARD_COLS) * 2 + 1);
    }
    mLift = 0;
    if (slot == MCARLO_BOARD_CARDS - 1)
        sMCarloCardsTail = this;
    mVisible = 1;
    mStep.x = 0;
    mStep.y = 0;
    mState = CARD_WAITING;
    mNext = 0;
    mPrev = mNext;
}

void dMgMCarloCardObj_c::DealIn(int slot) {
    Vector2 delta;

    if (slot >= MCARLO_BOARD_CARDS) {
        return;
    }

    if (mSlot >= MCARLO_BOARD_CARDS) {
        mPos.x = (MCARLO_DECK_PILE_X - ((sMCarloDeckSize >> 2) << 1)) << 12;
        mPos.y = -FX32_CONST(48);
        sMCarloCardsTail = this;
        mState = CARD_ENTERING;
    } else if (mState == CARD_WAITING) {
        mPos.x = (MCARLO_DECK_PILE_X - ((sMCarloDeckSize >> 2) << 1)) << 12;
        mPos.y = -FX32_CONST(48);
        mState = CARD_MOVING;
        sMCarloCardsMoving++;
    } else {
        mState = CARD_MOVING;
        sMCarloCardsMoving++;
    }

    mTarget.x = ((slot % MCARLO_BOARD_COLS) * MCARLO_CARD_STEP_X + MCARLO_BOARD_LEFT) << 12;
    mTarget.y = ((slot / MCARLO_BOARD_COLS) * MCARLO_ROW_STEP_Y) << 12;
    mSlot = (short)slot;

    delta.SetDiff(&mTarget, &mPos);
    mStep = delta;
    mStep.Scale(MCARLO_DEAL_SPEED);

    if (mStep.x < 0) {
        mStep.x = -mStep.x;
    }
    if (mStep.y < 0) {
        mStep.y = -mStep.y;
    }
}

void dMgMCarloCardObj_c::FlipAway(int slot) {
    mDealDelay = (short)((MCARLO_BOARD_COLS - 1 - slot % MCARLO_BOARD_COLS) * 2);
    mState = CARD_LEAVING;
}

int dMgMCarloCardObj_c::IsPairWith(dMgMCarloCardObj_c *other) {
    int slot, otherSlot, columnDistance, rowDistance;
    if (other->mFace == mFace) {
        otherSlot = other->mSlot;
        slot = mSlot;
        columnDistance = slot % MCARLO_BOARD_COLS - otherSlot % MCARLO_BOARD_COLS;
        rowDistance = slot / MCARLO_BOARD_COLS - otherSlot / MCARLO_BOARD_COLS;
        if (columnDistance < 0)
            columnDistance = -columnDistance;
        if (columnDistance < MCARLO_ADJACENT) {
            if (rowDistance < 0)
                rowDistance = -rowDistance;
            if (rowDistance < MCARLO_ADJACENT)
                return 1;
        }
    }
    return 0;
}

int dMgMCarloCardObj_c::HitTest(void) {
    u8 touchSlot;
    int touching;
    int touchXOffset, touchYOffset;

    if (sMCarloPickAllowed == 0)
        return 0;
    if (dScMgMCarlo_c::BoardBusy() == 0) {
        touching = 0;
        touchSlot = gActivePlayerSlot;
        if (gTouchInfo[touchSlot].held) {
            if (gTouchInfo[touchSlot].edge)
                touching = 1;
        }
        if (touching != 0) {
            touchXOffset = gTouchInfo[touchSlot].x - (mPos.x >> 12);
            touchYOffset = gTouchInfo[touchSlot].y - (mPos.y >> 12);
            if (touchXOffset > MCARLO_TOUCH_X_MIN && touchXOffset < MCARLO_TOUCH_X_END && touchYOffset > 0 && touchYOffset < MCARLO_TOUCH_Y_END)
                return 1;
        }
    }
    return 0;
}

void dMgMCarloCardObj_c::Update(int slot) {
    switch (mState) {
    case CARD_WAITING:
        mDealDelay -= 1;
        if (mDealDelay != 0)
            return;
        sMCarloDeckSize--;
        DealIn(slot);
        return;

    case CARD_IDLE:
        if (mSlot != slot) {
            DealIn(slot);
            return;
        }
        if (HitTest() == 0)
            return;
        if (sMCarloFirstPick == 0) {
            sMCarloFirstPick = this;
            mState = CARD_SELECTED;
            Sound::PlayBank2_2D(NCS_SE_MGM_C_TOUCH);
            return;
        }
        if (IsPairWith(sMCarloFirstPick) != 0) {
            sMCarloSecondPick = this;
            sMCarloBoardDelay[0] = MCARLO_PAIR_DELAY_FRAMES;
            mState = CARD_SELECTED;
            Sound::PlayBank2_2D(NCS_SE_MGM_C_SOROU);
            if (sMgCoinsBetPlaced == 0)
                sMgCoinsBetPlaced = 1;
            return;
        }
        Sound_PlayBank2_2D(NCS_SE_SYS_BUZZER);
        {
            dMgMCarloCardObj_c *first = sMCarloFirstPick;
            first->mState = CARD_IDLE;
        }
        sMCarloFirstPick = 0;
        return;

    case CARD_SELECTED:
        if (HitTest() == 0)
            return;
        mState = CARD_IDLE;
        if (sMCarloFirstPick != this)
            return;
        if (sMCarloSecondPick != 0)
            return;
        Sound::PlayBank2_2D(NCS_SE_MGM_C_CANCEL);
        sMCarloFirstPick = 0;
        return;

    case CARD_ENTERING:
    case CARD_MOVING:
        ApproachLinear(mPos.x, mTarget.x, mStep.x);
        ApproachLinear(mPos.y, mTarget.y, mStep.y);
        ApproachLinear(mLift, FX32_CONST(4), FX32_CONST(0.1875));
        if (mPos.Dist(&mTarget) != 0)
            return;
        if (mLift != FX32_CONST(4))
            return;
        mState = CARD_IDLE;
        ApproachLinear(sMCarloCardsMoving, 0, 1);
        mStep.x = 0;
        mStep.y = 0;
        return;

    case CARD_LEAVING:
        if (ApproachLinear2(mDealDelay, 0, 1) == 0)
            return;
        ApproachLinear(mPos.x, -FX32_CONST(48), FX32_CONST(16));
        return;

    default:
        break;
    }
}

void dMgMCarloCardObj_c::Render(void) {
    unsigned char state;
    if (mVisible == 0)
        return;
    state = mState;
    if (state == CARD_WAITING)
        return;
    if (state == CARD_SELECTED) {
        if ((gGlobalTimer & MCARLO_BLINK_BIT) != 0)
            return;
    }
    {
        int frameIndex = (mFace + 1) * MCARLO_FLIP_FRAMES + (mLift >> 12);
        unsigned short sprite = sMCarloCardFrameSprites[frameIndex];
        Hud_RenderSprite(sMCarloCardSprites[sprite], (mPos.x >> 12) + MCARLO_SPRITE_CENTER, (mPos.y >> 12) + MCARLO_SPRITE_CENTER, -1,
                         -1);
    }
}

void dScMgMCarlo_c::SetupBoard(dMgMCarloCardObj_c *cards) {
    int stars;
    dScMgBase_c *active;
    short face;
    short cardIndex;
    short slot;
    dMgMCarloCardObj_c *card;
    dMgMCarloCardObj_c *previous;
    dMgMCarloCardObj_c *linkTail;
    dMgMCarloCardObj_c *savedNext;

    active = gMgScene;
    stars = (active != 0) ? active->mHudScore : 0;

    if (stars < MCARLO_MEDIUM_STARS) {
        sMCarloCols = 6;
        sMCarloRows = 6;
        sMCarloPayout = 5;
    } else if (stars < MCARLO_HARD_STARS) {
        sMCarloCols = 8;
        sMCarloRows = 7;
        sMCarloPayout = 8;
    } else {
        sMCarloCols = 10;
        sMCarloRows = 8;
        sMCarloPayout = 10;
    }

    sMCarloDeckSize = sMCarloRows * sMCarloCols;
    sMCarloCardTotal = sMCarloRows * sMCarloCols;

    do {
        for (face = 0; face < MCARLO_NUM_FACES; face++) {
            if (face < sMCarloRows)
                sMCarloFaceCounts[face] = sMCarloCols;
            else
                sMCarloFaceCounts[face] = 0;
        }

        cardIndex = 0;
        card = cards;
        for (; cardIndex < MCARLO_DECK_CARDS; cardIndex++) {
            card->Init(cardIndex);
            if (cardIndex < sMCarloCardTotal) {
                card->mFace = (unsigned char)dScMgMCarlo_c::DrawCardValue();
            }
            card++;
        }

        slot = 0;
        sMCarloFirstPick = 0;
        sMCarloSecondPick = 0;
        sMCarloBoardDelay[0] = 0;
        sMCarloCardsMoving = 0;
        sMCarloDealProgress = 0;
        sMCarloCards = cards;

        if (sMCarloCardTotal - 1 > 0) {
            previous = cards;
            do {
                linkTail = &cards[slot + 1];
                savedNext = previous->mNext;
                previous->mNext = linkTail;
                linkTail->mPrev = previous;
                while (linkTail->mNext != 0) {
                    linkTail = linkTail->mNext;
                }
                linkTail->mNext = savedNext;
                previous++;
                slot++;
            } while (slot < sMCarloCardTotal - 1);
        }
    } while (dScMgMCarlo_c::HasRemovablePair() == 0);
}

int dScMgMCarlo_c::HasRemovablePair(void) {
    dMgMCarloCardObj_c *first, *second;
    first = sMCarloCards;
    while (first != 0 && first->mSlot < MCARLO_BOARD_CARDS) {
        second = first->mNext;
        while (second != 0 && second->mSlot < MCARLO_BOARD_CARDS) {
            if (first->IsPairWith(second) != 0)
                return 1;
            second = second->mNext;
        }
        first = first->mNext;
    }
    return 0;
}

int dScMgMCarlo_c::BoardBusy(void) {
    int busy = 1;
    short target;
    short shown;
    shown = (short)(sMCarloDealProgress >> 12);
    target = (short)sMCarloCardTotal;
    if (target > MCARLO_BOARD_CARDS)
        target = MCARLO_BOARD_CARDS;
    if (shown == target) {
        if (sMCarloCardsMoving == 0) {
            if (sMCarloFirstPick == 0 || sMCarloSecondPick == 0)
                busy = 0;
        }
    }
    return busy;
}

int dScMgMCarlo_c::BoardReady(void) {
    int ready = 0;
    short target;
    short shown;
    shown = (short)(sMCarloDealProgress >> 12);
    target = (short)sMCarloCardTotal;
    if (target > MCARLO_BOARD_CARDS)
        target = MCARLO_BOARD_CARDS;
    if (shown == target) {
        if (sMCarloCardsMoving == 0) {
            if (sMCarloFirstPick == 0 || sMCarloSecondPick == 0)
                ready = 1;
        }
    }
    return ready;
}

int dScMgMCarlo_c::DrawCardValue(void) {
    unsigned char drawnFace = 0;
    int total = 0;
    int face;
    for (face = 0; face < MCARLO_NUM_FACES; face++)
        total += sMCarloFaceCounts[face];
    total = RAND_FX_SCALE(total);
    for (face = 0; face < MCARLO_NUM_FACES; face++) {
        total -= sMCarloFaceCounts[face];
        if (total < 0) {
            drawnFace = (unsigned char)face;
            sMCarloFaceCounts[face]--;
            break;
        }
    }
    return drawnFace;
}

void dScMgMCarlo_c::FlipDealtCards(void) {
    dMgMCarloCardObj_c *node = sMCarloCards;
    short slot = 0;
    if ((sMCarloDealProgress >> 12) <= 0)
        return;
    do {
        if (node == 0)
            return;
        node->FlipAway(slot);
        slot = slot + 1;
        node = node->mNext;
    } while (slot < (sMCarloDealProgress >> 12));
}

void dScMgMCarlo_c::UpdateBoard(void) {
    dMgMCarloCardObj_c *head = sMCarloCards;
    dMgMCarloCardObj_c *card;
    short slot;

    if (sMCarloFirstPick != 0) {
        if (sMCarloSecondPick != 0) {
            if (--sMCarloBoardDelay[0] == 0) {
                if (sMCarloFirstPick->mSlot > sMCarloSecondPick->mSlot)
                    sMCarloDealProgress = sMCarloSecondPick->mSlot << 12;
                else
                    sMCarloDealProgress = sMCarloFirstPick->mSlot << 12;

                {
                    dMgMCarloCardObj_c *first = sMCarloFirstPick;
                    if (sMCarloCards == first)
                        sMCarloCards = first->mNext;
                    if (sMCarloCardsTail == first)
                        sMCarloCardsTail = first->mPrev;
                    if (first->mPrev != 0)
                        first->mPrev->mNext = first->mNext;
                    if (first->mNext != 0)
                        first->mNext->mPrev = first->mPrev;
                    first->mNext = 0;
                    first->mPrev = first->mNext;
                }
                {
                    dMgMCarloCardObj_c *second = sMCarloSecondPick;
                    if (sMCarloCards == second)
                        sMCarloCards = second->mNext;
                    if (sMCarloCardsTail == second)
                        sMCarloCardsTail = second->mPrev;
                    if (second->mPrev != 0)
                        second->mPrev->mNext = second->mNext;
                    if (second->mNext != 0)
                        second->mNext->mPrev = second->mPrev;
                    second->mNext = 0;
                    second->mPrev = second->mNext;
                }

                sMCarloSecondPick = 0;
                sMCarloFirstPick = 0;
                ApproachLinear(sMCarloCardTotal, 0, 2 );
            }
            card = head;
            for (slot = 0; slot < (sMCarloDealProgress >> 12); slot++) {
                if (card == 0)
                    return;
                if (card->mState == CARD_ENTERING)
                    card->Update(slot);
                card = card->mNext;
            }
            return;
        }
    }

    {
        int target = (short)sMCarloCardTotal;
        if (target > MCARLO_BOARD_CARDS)
            target = MCARLO_BOARD_CARDS;
        ApproachLinear(sMCarloDealProgress, target << 12, FX32_CONST(0.5));
    }
    card = head;
    for (slot = 0; slot < (sMCarloDealProgress >> 12); slot++) {
        if (card == 0)
            return;
        card->Update(slot);
        card = card->mNext;
    }
}

dMgMCarloCardObj_c::~dMgMCarloCardObj_c() {}

OamAttr *sMCarloCardSprites[19] = {
    sMgCardSprites[0],  sMgCardSprites[1],  sMgCardSprites[2],  sMgCardSprites[11],
    sMgCardSprites[12], sMgCardSprites[13], sMgCardSprites[14], sMgCardSprites[3],
    sMgCardSprites[4],  sMgCardSprites[5],  sMgCardSprites[6],  sMgCardSprites[9],
    sMgCardSprites[10], sMgCardSprites[7],  sMgCardSprites[8],  sMgCardSprites[15],
    sMgCardSprites[16], sMgCardSprites[17], sMgCardSprites[18],
};

short sMCarlo2BoardDelay[0x28];
