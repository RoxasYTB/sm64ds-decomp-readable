#define CARD_RANK_PAIR           1
#define CARD_RANK_TWO_PAIR       2
#define CARD_RANK_THREE_OF_KIND  3
#define CARD_RANK_FULL_HOUSE     4
#define CARD_RANK_FOUR_OF_KIND   5
#define CARD_RANK_FIVE_OF_KIND   6
#define CARD_BUTTON_HALF_W       0x48
#define CARD_BUTTON_HALF_H       0x14
#define CARD_ROW_FIRST_X         0x2c
#define CARD_ROW_STEP            0x28
#define CARD_PAYOUT_SPRITE_X     40
#define CARD_PAYOUT_ROW_Y        0xc
#define CARD_PAYOUT_ROW_STEP     0x10
#define CARD_PAYOUT_OVERLAY_Y    56

#include "minigame/picture_poker.h"
#include "nitro/hw/io_registers.h"
#include "base_types.h"
#include "engine/math/vector_2d.h"
#include "engine/render/sprite_attributes.h"
#include "game/player/player_controls.h"
#include "game/game_decls.h"
#include "audio/sound_player.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/course_random.h"
#include "nitro/gx/gx_vram_load.h"
#include "nitro/gx/gx_2d.h"
#include "nitro/gx/gx_background_control.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"
#include "minigame/minigame_banner_ids.h"
#include "minigame/minigame_limits.h"

#define ASSET_D_2D_MG_CARD_UP_NCG_BIN 0x00bd
#define ASSET_D_2D_MG_CARD_UP_NCL_BIN 0x00be

#define ASSET_D_2D_MG_CARD_NCL_BIN 0x00bb

#define CARD_HAND_SIZE   5
#define CARD_FACE_FRAMES 5
#define CARD_SORT_KEY_BEST -2
#define CARD_SORT_KEY_NEXT -1
#define CARD_FACE_START_WEIGHT 5
#define CARD_MULTI_SWAP_MIN 2
#define CARD_PAYOUT_ROW_BOTTOM_Y 0xb0

#define CARD_ROUND_START         1
#define CARD_ROUND_DEAL_IN       2
#define CARD_ROUND_PAUSE         3
#define CARD_ROUND_PICK          4
#define CARD_ROUND_PLAYER_DRAW   5
#define CARD_ROUND_MARK_DEALER   6
#define CARD_ROUND_DEALER_DRAW   7
#define CARD_ROUND_REVEAL        8
#define CARD_ROUND_ARRANGE       9
#define CARD_ROUND_WAIT_HOME     10
#define CARD_ROUND_LIFT          11
#define CARD_ROUND_SHOW_RANKS    12
#define CARD_ROUND_RESOLVE       13
#define CARD_END_SHOW_RESULT     0xe
#define CARD_END_PAYOUT          0xf
#define CARD_END_WAIT_COINS      0x10
#define CARD_END_CHECK_CREDITS   0x11
#define CARD_END_WAIT_FLY_OFF    0x12
#define CARD_DEAL_PAUSE_FRAMES   16
#define CARD_LIFT_DELAY_FRAMES   20
#define CARD_BANNER_X            0x80
#define CARD_DEALER_BANNER_Y     0x48
#define CARD_PLAYER_BANNER_Y     0x78
#define CARD_TOP_SCREEN_Y_OFFSET 0x20
#define CARD_BLEND_EVA           0x10
#define CARD_BLEND_EVB           8
#define CARD_OAM_MODE_MASK       0xc00
#define CARD_OAM_MODE_XLU        0x400
#define CARD_OAM_PALETTE_MASK    0xf000
#define CARD_OAM_TMPL_END        0xffff
#define CARD_BLINK_BIT           8
#define CARD_PAIR_SIZE           2
#define CARD_HIGHLIGHT_NONE      0
#define CARD_HIGHLIGHT_PLAYER    1
#define CARD_HIGHLIGHT_DEALER    2
#define CARD_HUD_BLINK_BIT       0x10
#define CARD_TOUCH_X_MIN         8
#define CARD_TOUCH_X_END         0x29
#define CARD_TOUCH_Y_END         0x31
#define CARD_HAND_BASE_Y_ROW     5
#define CARD_NUM_FACES   6
#define CARD_LAST_FACE   (CARD_NUM_FACES - 1)
#define CARD_NO_FACE     6
#define CARD_MAIN_OBJ_PLTT_BYTES 0x20
#define CARD_SUB_OBJ_PLTT_BYTES  0x100
#define CARD_SPRITE_CENTER       24
#define CARD_HALF_SECOND   30
#define CARD_ONE_SECOND    60
#define CARD_RESULT_DELAY  90
#define CARD_CREDITS_X     0xc
#define CARD_CREDITS_Y     0xc
#define CARD_TALLY_X       0xe0
#define CARD_TALLY_Y       0x14
#define CARD_HUD_X         0x80
#define CARD_HUD_Y         0x58
#define CARD_PAYOUT_X      0x14

#define CARD_IDLE     0
#define CARD_FLY_IN   1
#define CARD_IN_HAND  2
#define CARD_SELECTED 3
#define CARD_DISCARD  4
#define CARD_DEAL     5
#define CARD_AT_DECK  6
#define CARD_FLY_HOME 7
#define CARD_HOME     8
#define CARD_SETTLE   9
#define CARD_FLY_OFF  0xa

typedef struct 
{
  s32 v[5];
} Five;

typedef struct OamAttrTmpl {
    u32 attr0;
    u16 attr2;
    u16 attr3;
} OamAttrTmpl;

extern "C" {
extern OamAttr *sCardObjSprites[];
extern OamAttr *sMgCardSprites[];
extern void Hud_RenderSprite(OamAttr *sprite, int x, int y, int a3, int a4);
extern "C" void *sCardPayoutHighlightRow0Sprites[];
extern "C" void *sCardPayoutHighlightRow1Sprites[];
extern "C" void *sCardPayoutHighlightRow2Sprites[];
extern "C" void *sCardPayoutHighlightRow3Sprites[];
extern "C" void *sCardPayoutHighlightRow4Sprites[];
extern "C" void *sCardPayoutHighlightRow5Sprites[];
int sCardFaceWeights[6] = {5, 5, 5, 5, 5, 5};
OamAttr **sCardPayoutHighlightSprites[] = {
    (OamAttr **)sCardPayoutHighlightRow0Sprites, (OamAttr **)sCardPayoutHighlightRow1Sprites,
    (OamAttr **)sCardPayoutHighlightRow2Sprites, (OamAttr **)sCardPayoutHighlightRow3Sprites,
    (OamAttr **)sCardPayoutHighlightRow4Sprites, (OamAttr **)sCardPayoutHighlightRow5Sprites};
int sCardHandPayouts[7] = {0, 2, 3, 4, 6, 8, 16};
unsigned short sCardFaceSprites[36] = {0, 0, 0, 0, 0, 0,  1, 2, 4, 3, 0,  1,  2, 6, 5, 0,  1,  2,
                                       8, 7, 0, 1, 2, 10, 9, 0, 1, 2, 12, 11, 0, 1, 2, 14, 13, 0};
extern "C" OamAttr sCardHudSprite0[];
extern "C" OamAttr sCardHudSprite1[];
OamAttr *sCardHudSprites[] = {sCardHudSprite0, sCardHudSprite1};
extern int sCardSelectLocked[];
extern int sCardSwapRequested;
extern int sCardUnusedFlag;
extern const Five sCardHandOrder;
extern void RenderOamMainScreen(OamAttr *a0, int a1, int a2, int a3, int a4);
extern void Mg_DrawScoreTally(void *a0, int a1, int a2, int a3);
extern "C" OamAttr sCardPayoutOverlayOam[];
OamAttr *sCardPayoutOverlaySprite = sCardPayoutOverlayOam;
extern void Mg_SaveRecordPair(int a0, int a1);
extern void Mg_ShowBanner(int a0, int a1, int a2, int a3, int a4, s16 a5);
extern void Mg_SubmitScore(int v);
extern void Mg_SetSharedState(int v);
extern int sMgCoinsBetPlaced;
extern int sCardDrawsLeft;
extern int gMgCoinsInPlay;
extern void FreeGfxSlotsById(int arg);
extern s16 gMgCoinsStatus;
extern u8 gMainScreenLayers;
extern u8 gSubScreenLayers;
extern void *LoadFile(int);
extern int GetGameLanguage(void);
extern void DecompressLZ16(void *, void *);
}
void MgCoins_Update(void);
extern void MgCoins_StartPayout(int a);
extern void MgCoins_Reset(void);
extern void LoadCard2SubBg3(void *);

void *dScMgCard_c_classInit() {
    return new dScMgCard_c;
}

s32 dScMgCard_c::InitResources()
{
    void *mainTiles, *mainPalette, *subTiles, *subPalette;
    int pos[2];

    Mg_SetTopScreenYOffset(CARD_TOP_SCREEN_Y_OFFSET);
    LoadCard2SubBg3(this);
    gMainScreenLayers = DISPLAY_LAYER_BG0 | DISPLAY_LAYER_OBJ;
    gSubScreenLayers = DISPLAY_LAYER_BG3 | DISPLAY_LAYER_OBJ;
    mainTiles = LoadFile(ASSET_D_2D_MG_CARD_UP_NCG_BIN);
    mainPalette = LoadFile(ASSET_D_2D_MG_CARD_UP_NCL_BIN);
    subTiles = LoadFile(sCardNcgByLanguage[GetGameLanguage()]);
    subPalette = LoadFile(ASSET_D_2D_MG_CARD_NCL_BIN);
    DecompressLZ16(mainTiles, G2_GetOBJCharPtr());
    GX_LoadOBJPltt(mainPalette, 0, CARD_MAIN_OBJ_PLTT_BYTES);
    DecompressLZ16(subTiles, G2S_GetOBJCharPtr());
    GXS_LoadOBJPltt(subPalette, 0, CARD_SUB_OBJ_PLTT_BYTES);
    Deallocate(mainTiles);
    Deallocate(mainPalette);
    Deallocate(subTiles);
    Deallocate(subPalette);
    G2_SetBlendAlpha(0, 1, CARD_BLEND_EVA, CARD_BLEND_EVB);
    G2S_BlendNone();

    {
        OamAttrTmpl *entry = (OamAttrTmpl *)sCardPayoutOverlaySprite;
        u16 last;
        do {
            entry->attr0 = (entry->attr0 & ~CARD_OAM_MODE_MASK) | CARD_OAM_MODE_XLU;

            u16 bits = entry->attr2;
            entry->attr2 = (bits & ~CARD_OAM_PALETTE_MASK);
            last = entry->attr3;
            entry++;
        } while (last != CARD_OAM_TMPL_END);
    }

    G2_SetBG0Priority(1);

    Camera_InitDealerView(&mCamera);
    if (mDealer.Load() == 0)
        return 0;

    {
        int y = CARD_ROW_FIRST_X;
        int i;
        for (i = 0; i < CARD_HAND_SIZE; i++) {
            pos[0] = y << 12;
            pos[1] = FX32_CONST(128);
            mArray1[i].DealIn(pos);
            pos[1] = FX32_CONST(16);
            mArray2[i].DealIn(pos);
            y += CARD_ROW_STEP;
        }
    }

    mState = 0;
    mStateTimer = 0;
    mCredits = Mg_GetSavedRecord0();
    mCreditsShown = mCredits;
    {
        int r = Mg_GetSavedRecord1();
        if (gMgScene != 0)
            gMgScene->mHudScore = r;
    }
    mScore = 0;
    Mg_PlaceBannersOnTopScreen();
    StartRound(-1);
    return 1;
}

void dScMgCard_c::StartRound(int mode)
{
    int i;

    mDealCount = 0;
    mPlayerHandFace = CARD_NO_FACE;
    mPlayerHandFace2 = CARD_NO_FACE;
    mDealerHandFace = CARD_NO_FACE;
    mDealerHandFace2 = CARD_NO_FACE;
    mDealer.StartShuffle(4 , CARD_HAND_SIZE, &mDealCount);

    mDealer.mReserved = 1;
    mDealer.mHand = 2;
    dScMgCard_c::FillWeights(CARD_FACE_START_WEIGHT);

    for (i = 0; i < CARD_HAND_SIZE; i++) {
        mArray1[i].Redeal();
        mArray2[i].Redeal();
    }

    MgCoins_Reset();

    gMgCoinsShowDelta = 1;
    sCardSwapRequested = 0;
    sCardSelectLocked[0] = 0;
    sCardUnusedFlag = 0;
    mUnusedFlag = 0;
    sCardDrawsLeft = 1;
    mState = 1;
}

int dScMgCard_c::CanEndState(int mode)
{
    switch (mState) {
    case CARD_END_SHOW_RESULT: {
        int r = dScMgCard_c::CompareHands(mArray1, mArray2);
        if (r == -1)
            FreeGfxSlotsById(MG_BANNER_TOO_BAD);
        else if (r == 1)
            FreeGfxSlotsById(MG_BANNER_YOU_WIN);
        mStateTimer = 0;
        mState += 1;
        break;
    }
    case CARD_END_PAYOUT:
        if (mDealer.IsIdle() != 0) {
            int r = dScMgCard_c::CompareHands(mArray1, mArray2);
            if (r == -1) {
                MgCoins_StartLose();
                mStateTimer = 0;
            } else if (r == 1) {
                int v = sCardHandPayouts[dScMgCard_c::EvaluateHand(mArray1, 0)];
                MgCoins_StartPayout(v * gMgCoinsInPlay);
                mStateTimer = 0;
            } else {
                MgCoins_StartRefund();
                mStateTimer = CARD_HALF_SECOND;
            }
            mState += 1;
        }
        break;
    case CARD_END_WAIT_COINS:
        if (gMgCoinsStatus == 1) {
            int r = dScMgCard_c::CompareHands(mArray1, mArray2);
            dScMgCard_c::EvaluateHand(mArray1, 0);
            if (r == -1) {
                mState += 1;
            } else {
                return 1;
            }
        } else {
            if (ApproachLinear2(mStateTimer, 0, 1) != 0)
                FreeGfxSlotsById(MG_BANNER_NONE);
        }
        break;
    case CARD_END_CHECK_CREDITS: {
        int i;
        dScMgBase_c *g = gMgScene;
        if ((g != 0 ? g->mCredits : 0) != 0)
            return 1;
        for (i = 0; i < CARD_HAND_SIZE; i++) {
            mArray1[i].FlyOff();
            mArray2[i].FlyOff();
        }
        mStateTimer = CARD_ONE_SECOND;
        mState += 1;
        break;
    }
    case CARD_END_WAIT_FLY_OFF:
        if (ApproachLinear2(mStateTimer, 0, 1) != 0)
            return 1;
        break;
    }
    return 0;
}

void dScMgCard_c::OnDealDone() {
    int x = mHudScore;
    int v;
    if (x < 5) {
        v = 1;
    } else if (x < 10) {
        v = 2;
    } else if (x < 15) {
        v = 3;
    } else {
        v = 4;
    }
    MgCoins_RaiseBet(v);
}

void dScMgCard_c::UpdateState()
{
    int cnt3;
    int i;
    int j;
    int k;
    int n;
    int ok;
    int idx;
    int v5;
    int v4;
    int r;
    int a;
    int b;
    int t4;
    int t5;
    dScMgBase_c *g;
    int a0;
    int a1;
    s16 cnt;

    switch (mState) {
    case CARD_ROUND_START:
        if (mPromptBlinkCount == 0) {
            mPromptEnabled = 1;
            mPromptBlinkCount = 1;
            mPromptBlinkTimer = 0;
        }
        if (mDealer.IsBusy() != 0)
            mState++;
        break;
    case CARD_ROUND_DEAL_IN:
        if (mDealer.IsIdle() != 0) {
            mStateTimer = CARD_DEAL_PAUSE_FRAMES;
            mState++;
        } else {
            cnt = mDealCount;
            if (cnt > 0) {
                idx = cnt - 1;
                if (cnt != 0) {
                    if (mArray1[idx].mState == CARD_IDLE) {
                        mArray1[idx].mState = CARD_FLY_IN;
                        mArray2[idx].mState = CARD_FLY_IN;
                    }
                }
            }
        }
        break;
    case CARD_ROUND_PAUSE:
        mStateTimer--;
        if (mStateTimer == 0)
            mState++;
        break;
    case CARD_ROUND_PICK:
        ok = 0;
        if (gTouchInfo[gActivePlayerSlot].held != 0 && gTouchInfo[gActivePlayerSlot].edge != 0)
            ok = 1;
        if (ok != 0 && dScMgCard_c::AllLifted(mArray1) != 0 && sCardSelectLocked[0] == 0) {
            v5 = gTouchInfo[gActivePlayerSlot].x;
            v4 = gTouchInfo[gActivePlayerSlot].y;
            if (dScMgCard_c::AllInState(mArray1, CARD_IN_HAND) != 0) {
                r = v5 - CARD_HUD_X;
                if (r < 0)
                    r = -r;
                if (r < CARD_BUTTON_HALF_W) {
                    r = v4 - CARD_HUD_Y;
                    if (r < 0)
                        r = -r;
                    if (r < CARD_BUTTON_HALF_H) {
                        sCardSwapRequested = 1;
                        sCardSelectLocked[0] = 1;
                        mState++;
                        sMgCoinsBetPlaced = 1;
                        Sound::PlayBank2_2D(NCS_SE_MGM_C_CHANGE);
                        g = gMgScene;
                        a0 = g ? g->mCredits : 0;
                        a1 = g ? g->mHudScore : 0;
                        Mg_SaveRecordPair(a0, a1);
                    }
                }
            } else {
                r = v5 - CARD_HUD_X;
                if (r < 0)
                    r = -r;
                if (r < CARD_BUTTON_HALF_W) {
                    r = v4 - CARD_HUD_Y;
                    if (r < 0)
                        r = -r;
                    if (r < CARD_BUTTON_HALF_H) {
                        sCardSwapRequested = 1;
                        sCardSelectLocked[0] = 1;
                        mState++;
                        sMgCoinsBetPlaced = 1;
                        Sound::PlayBank2_2D(NCS_SE_MGM_C_CHANGE);
                        g = gMgScene;
                        a0 = g ? g->mCredits : 0;
                        a1 = g ? g->mHudScore : 0;
                        Mg_SaveRecordPair(a0, a1);
                        cnt3 = 0;
                        i = cnt3;
                        do {
                            r = mArray1[i].mState;
                            i++;
                            if (r == CARD_SELECTED)
                                cnt3++;
                        } while (i < CARD_HAND_SIZE);
                        if (cnt3 < CARD_MULTI_SWAP_MIN)
                            Sound::PlayBank2_2D(NCS_SE_MGM_C_TURN_ONLY);
                        else
                            Sound::PlayBank2_2D(NCS_SE_MGM_C_TURN_ALL1);
                    }
                }
            }
        }
        break;
    case CARD_ROUND_PLAYER_DRAW:
        if (sCardSelectLocked[0] != 0 && dScMgCard_c::AllInState(mArray1, CARD_IN_HAND) != 0 &&
            mDealer.IsIdle() != 0) {
            mState++;
        } else if (mDealer.IsIdle() != 0) {
            r = dScMgCard_c::CountInState(mArray1, CARD_AT_DECK);
            if (r != 0) {
                mDealCount = 0;
                mDealer.mReserved = 0;
                mDealer.StartDeal((s16)r, &mDealCount);
            }
        } else {
            r = dScMgCard_c::FindInState(mArray1, CARD_AT_DECK);
            if (r > -1 && mDealCount != 0) {
                mArray1[r].mState = CARD_DEAL;
                mDealCount--;
            }
        }
        break;
    case CARD_ROUND_MARK_DEALER:
        dScMgCard_c::MarkSingles(mArray2);
        mState++;
        break;
    case CARD_ROUND_DEALER_DRAW:
        if (dScMgCard_c::AllInState(mArray2, CARD_FLY_IN) != 0 && mDealer.IsIdle() != 0) {
            sCardDrawsLeft--;
            if (sCardDrawsLeft == 0) {
                mState++;
            } else {
                mState = CARD_ROUND_PICK;
                sCardSwapRequested = 0;
                sCardSelectLocked[0] = 0;
                sCardUnusedFlag = 0;
            }
        } else if (mDealer.IsIdle() != 0) {
            r = dScMgCard_c::CountInState(mArray2, CARD_AT_DECK);
            if (r != 0) {
                mDealCount = 0;
                mDealer.mReserved = 0;
                mDealer.StartDeal((s16)r, &mDealCount);
            }
        } else {
            r = dScMgCard_c::FindInState(mArray2, CARD_AT_DECK);
            if (r > -1 && mDealCount != 0) {
                mArray2[r].mState = CARD_DEAL;
                mDealCount--;
            }
        }
        break;
    case CARD_ROUND_REVEAL:
        j = 0;
        mPromptEnabled = j;
        do {
            mArray2[j].mState = CARD_IN_HAND;
            j++;
        } while (j < CARD_HAND_SIZE);
        mState++;
        break;
    case CARD_ROUND_ARRANGE:
        a = dScMgCard_c::ArrangeHand(mArray1);
        b = dScMgCard_c::ArrangeHand(mArray2);
        if (a != 0 || b != 0)
            Sound::PlayBank2_2D(NCS_SE_MGM_C_SORT);
        mState++;
        break;
    case CARD_ROUND_WAIT_HOME:
        if (dScMgCard_c::AllInState(mArray1, CARD_HOME) != 0 && dScMgCard_c::AllInState(mArray2, CARD_HOME) != 0) {
            mStateTimer = CARD_LIFT_DELAY_FRAMES;
            mState++;
        }
        break;
    case CARD_ROUND_LIFT:
        mStateTimer--;
        if (mStateTimer == 0) {
            k = 0;
            do {
                mArray1[k].mLiftFlag = 1;
                mArray2[k].mLiftFlag = 1;
                k++;
            } while (k < CARD_HAND_SIZE);
            dScMgCard_c::SettleHand(mArray1);
            dScMgCard_c::SettleHand(mArray2);
            Sound::PlayBank2_2D(NCS_SE_MGM_C_TURN_POKER);
            mStateTimer = CARD_ONE_SECOND;
            mState++;
        }
        break;
    case CARD_ROUND_SHOW_RANKS:
        mStateTimer--;
        if (mStateTimer == 0) {
            t4 = dScMgCard_c::EvaluateHand(mArray2, &mDealerHandFace);
            t5 = dScMgCard_c::EvaluateHand(mArray1, &mPlayerHandFace);
            if (sCardSelectLocked[0] != 0 && sCardSelectLocked[0] != 0) {
                Mg_ShowBanner(t4 + MG_BANNER_NO_PAIR, CARD_BANNER_X, CARD_DEALER_BANNER_Y, 0, -1, MG_BANNER_STYLE_SLIDE_TOP);
                Mg_ShowBanner(t5 + MG_BANNER_NO_PAIR, CARD_BANNER_X, CARD_PLAYER_BANNER_Y, 0, -1, MG_BANNER_STYLE_SLIDE_BOTTOM);
                if (t4 != t5) {
                    mDealerHandFace = CARD_NO_FACE;
                    mDealerHandFace2 = CARD_NO_FACE;
                    mPlayerHandFace = CARD_NO_FACE;
                    mPlayerHandFace2 = CARD_NO_FACE;
                } else if (mDealerHandFace != mPlayerHandFace) {
                    mDealerHandFace2 = CARD_NO_FACE;
                    mPlayerHandFace2 = CARD_NO_FACE;
                }
            }
            r = dScMgCard_c::CompareHands(mArray1, mArray2);
            if (r == -1) {
                g = gMgScene;
                a0 = g ? g->mCredits : 0;
                a1 = g ? g->mHudScore : 0;
                Mg_SaveRecordPair(a0, a1 - 1);
                mStateTimer = CARD_RESULT_DELAY;
            } else if (r == 1) {
                g = gMgScene;
                {
                    int *tbl = sCardHandPayouts;
                    int scale;
                    int prod;
                    a0 = g ? g->mCredits : 0;
                    r = tbl[t5];
                    scale = gMgCoinsInPlay;
                    prod = r * scale + a0;
                    r = g ? g->mHudScore : 0;
                    Mg_SaveRecordPair(prod, r + 1);
                }
                mStateTimer = CARD_HALF_SECOND;
            } else {
                mStateTimer = CARD_RESULT_DELAY;
            }
            mState++;
        }
        break;
    case CARD_ROUND_RESOLVE:
        mStateTimer--;
        if (mStateTimer == 0) {
            r = dScMgCard_c::CompareHands(mArray1, mArray2);
            if (r == -1) {
                mDealer.PlayLose();
                g = gMgScene;
                if (g != 0) {
                    if (g->mHudScore > 0) {
                        g->mHudScore = g->mHudScore - 1;
                    }
                }
                Mg_SetSharedState(MG_STATE_LOSE);
            } else if (r == 1) {
                mDealer.PlayWin();
                g = gMgScene;
                if (g != 0) {
                    if (g->mHudScore < MG_COUNTER_MAX) {
                        g->mHudScore++;
                    }
                    a1 = g->mHudScore;
                    if (a1 > g->mBestHudScore)
                        g->mBestHudScore = a1;
                }
                Mg_SubmitScore(mHudScore);
                Mg_SetSharedState(MG_STATE_WIN);
            } else {
                Mg_SetSharedState(MG_STATE_DRAW);
                Sound::PlayBank2_2D(NCS_SE_MGM_L_DRAW);
                Sound::PlayBank2_2D(NCS_SE_MGM_CASINO_DRAW);
            }
            mPromptEnabled = 0;
            mStateTimer = 0;
            mState++;
        }
        break;
    }

    for (n = 0; n < CARD_HAND_SIZE; n++) {
        mArray1[n].Update();
        mArray2[n].Update();
    }
    sCardSwapRequested = 0;
}

s32 dScMgCard_c::Behavior()
{
    mFrameCounter += 1;
    mDealer.Update();
    UpdateState();
    MgCoins_Update();
    return 1;
}

s32 dScMgCard_c::Render()
{
    int hiddenRank;
    short state;
    int i;
    int y;

    Camera_InitDealerView(&mCamera);

    state = this->mState;
    if (state > CARD_ROUND_PAUSE && state < CARD_END_CHECK_CREDITS) {
        hiddenRank = -1;
        if (state > CARD_END_SHOW_RESULT) {
            if (this->mFrameCounter & CARD_BLINK_BIT) {
                if (dScMgCard_c::CompareHands(mArray1, mArray2) == 1) {
                    hiddenRank = CARD_RANK_FIVE_OF_KIND - dScMgCard_c::EvaluateHand(mArray1, 0);
                }
            }
        }

        i = 0;
        y = CARD_PAYOUT_ROW_Y;
        for (; i < CARD_NUM_FACES; i++) {
            if (i != hiddenRank)
                RenderOamMainScreen(sCardPayoutRowSprites[i], CARD_PAYOUT_SPRITE_X, y, -1, -1);
            y += CARD_PAYOUT_ROW_STEP;
        }

        RenderOamMainScreen(sCardPayoutOverlaySprite, CARD_PAYOUT_SPRITE_X, CARD_PAYOUT_OVERLAY_Y, -1, -1);
    }

    DrawCredits(CARD_CREDITS_X, CARD_CREDITS_Y, 0);
    DrawScoreTally(CARD_TALLY_X, CARD_TALLY_Y, 1);

    if (this->mScore < this->mHudScore)
        this->mScore = this->mHudScore;
    Mg_SubmitScore(this->mScore);

    MgCoins_Draw();

    RenderHud();

    {
        int k;
        for (k = CARD_HAND_SIZE - 1; k >= 0; k--) {
            unsigned char face = mArray1[k].mValue;
            if ((this->mPlayerHandFace != face && this->mPlayerHandFace2 != face) ||
                (this->mFrameCounter & CARD_BLINK_BIT))
                mArray1[k].Render();
        }
    }

    {
        int k;
        for (k = CARD_HAND_SIZE - 1; k >= 0; k--) {
            unsigned char face = mArray2[k].mValue;
            if ((this->mDealerHandFace != face && this->mDealerHandFace2 != face) ||
                (this->mFrameCounter & CARD_BLINK_BIT))
                mArray2[k].Render();
        }
    }

    mDealer.Draw();
    return 1;
}

s32 dScMgCard_c::CleanupResources()
{
    sCardSwapRequested = 0;
    sCardSelectLocked[0] = 0;
    sCardUnusedFlag = 0;
    return 1;
}

void dScMgCard_c::FillWeights(int v) {
    int i;
    for (i = 0; i < CARD_NUM_FACES; i++) {
        sCardFaceWeights[i] = v;
    }
}

int dScMgCard_c::DrawCardValue(void)
{
  int value = 0;
  int sum = 0;
  int i;
  for (i = 0; i < CARD_NUM_FACES; i++)
  {
      sum += sCardFaceWeights[i];
  }

  sum = RAND_FX_SCALE(sum);
  for (i = 0; i < CARD_NUM_FACES; i++)
  {
      sum -= sCardFaceWeights[i];
      if (sum < 0) {
          value = i & 0xff;
          sCardFaceWeights[i] -= 1;
          break;
      }
  }

  return value;
}

int dScMgCard_c::FindInState(const dMgCardObj_c *hand, int state)
{
    int i;
    for (i = 0; i < CARD_HAND_SIZE; i++) {
        if (state == hand->mState)
            return i;
        hand++;
    }
    return -1;
}

int dScMgCard_c::CountInState(const dMgCardObj_c *hand, int state)
{
    int count = 0;
    int i;
    for (i = 0; i < CARD_HAND_SIZE; i++) {
        if (state == hand->mState)
            count++;
        hand++;
    }
    return count;
}

int dScMgCard_c::AllInState(const dMgCardObj_c *hand, int state)
{
    int i;
    for (i = 0; i < CARD_HAND_SIZE; i++) {
        if (state != hand->mState)
            return 0;
        hand++;
    }
    return 1;
}

int dScMgCard_c::AllLifted(const dMgCardObj_c *hand)
{
    int i;
    for (i = 0; i < CARD_HAND_SIZE; i++) {
        if (hand->mLift < FX32_CONST(4))
            return 0;
        hand++;
    }
    return 1;
}

int dScMgCard_c::CompareHands(const dMgCardObj_c *handA, const dMgCardObj_c *handB)
{
    short countsA[CARD_NUM_FACES];
    short countsB[CARD_NUM_FACES];
    short *countA = (short *)(int)countsA;
    short *countB = (short *)(int)countsB;
    int bestCountA, nextCountA;
    short bestFaceA, nextFaceA;
    int bestCountB, nextCountB;
    short bestFaceB, nextFaceB;
    int i;
    short faceTemp;

    countA[0] = 0;
    countA[1] = 0;
    countA[2] = 0;
    countA[3] = 0;
    countA[CARD_LAST_FACE - 1] = 0;
    countA[CARD_LAST_FACE] = 0;
    countB[0] = 0;
    countB[1] = 0;
    countB[2] = 0;
    countB[3] = 0;
    countB[CARD_LAST_FACE - 1] = 0;
    countB[CARD_LAST_FACE] = 0;

    bestCountA = 0;
    bestFaceA = CARD_NO_FACE;
    nextCountA = 0;
    nextFaceA = CARD_NO_FACE;
    bestCountB = 0;
    nextCountB = 0;
    bestFaceB = CARD_NO_FACE;
    nextFaceB = CARD_NO_FACE;

    for (i = 0; i < CARD_HAND_SIZE; i++) {
        countsA[handA->mValue]++;
        handA++;
        countsB[handB->mValue]++;
        handB++;
    }

    for (i = 0; i < CARD_NUM_FACES; i++) {
        if (bestCountA <= countsA[i]) {
            nextCountA = bestCountA;
            nextFaceA = bestFaceA;
            bestCountA = countsA[i];
            bestFaceA = i;
        } else if (nextCountA <= countsA[i]) {
            nextCountA = countsA[i];
            nextFaceA = i;
        }
        if (bestCountB <= countsB[i]) {
            nextCountB = bestCountB;
            nextFaceB = bestFaceB;
            bestCountB = countsB[i];
            bestFaceB = i;
        } else if (nextCountB <= countsB[i]) {
            nextCountB = countsB[i];
            nextFaceB = i;
        }
    }

    if (bestCountA == nextCountA && bestFaceA < nextFaceA) {
        faceTemp = bestFaceA;
        bestFaceA = nextFaceA;
        nextFaceA = faceTemp;
    }
    if (bestCountB == nextCountB && bestFaceB < nextFaceB) {
        faceTemp = bestFaceB;
        bestFaceB = nextFaceB;
        nextFaceB = faceTemp;
    }

    if (bestCountA > bestCountB) return 1;
    if (bestCountA < bestCountB) return -1;
    if (nextCountA > nextCountB) return 1;
    if (nextCountA < nextCountB) return -1;
    if (bestCountA == 1 && bestCountB == 1) return 0;
    if (bestFaceA > bestFaceB) return 1;
    if (bestFaceA < bestFaceB) return -1;
    if (nextCountA == 1 && nextCountB == 1) return 0;
    if (nextFaceA > nextFaceB) return 1;
    if (nextFaceA < nextFaceB) return -1;
    return 0;
}

int dScMgCard_c::EvaluateHand(const dMgCardObj_c *hand, s16 *out)
{
    s16 counts[CARD_NUM_FACES] = {0};
    int i;
    int j;
    int result = 0;
    int bestCount = 0;
    int nextCount = 0;
    s16 bestFace = CARD_NO_FACE;
    s16 nextFace = bestFace;

    for (i = 0; i < CARD_HAND_SIZE; i++) {
        counts[hand->mValue]++;
        hand++;
    }

    for (j = 0; j < CARD_NUM_FACES; j++) {
        s16 count = counts[j];
        if (bestCount <= count) {
            nextCount = bestCount;
            nextFace = bestFace;
            bestCount = count;
            bestFace = j;
        } else if (nextCount <= count) {
            nextCount = count;
            nextFace = j;
        }
    }

    if (bestCount == nextCount && bestFace < nextFace) {
        s16 faceTemp = bestFace;
        bestFace = nextFace;
        nextFace = faceTemp;
    }

    switch (bestCount) {
    case 2:
        result = (nextCount == CARD_PAIR_SIZE) ? CARD_RANK_TWO_PAIR : CARD_RANK_PAIR;
        break;
    case 3:
        result = (nextCount == CARD_PAIR_SIZE) ? CARD_RANK_FULL_HOUSE : CARD_RANK_THREE_OF_KIND;
        break;
    case 4:
        result = CARD_RANK_FOUR_OF_KIND;
        break;
    case 5:
        result = CARD_RANK_FIVE_OF_KIND;
        break;
    default:
        break;
    }

    if (out != 0) {
        if (bestCount > 1)
            out[0] = bestFace;
        if (nextCount > 1)
            out[1] = nextFace;
    }
    return result;
}

void dScMgCard_c::MarkSingles(dMgCardObj_c *hand){
    int i;
    dMgCardObj_c *card;
    short counts[CARD_NUM_FACES];
    short *count = (short *)(int)counts;
    count[0] = 0;
    count[1] = 0;
    count[2] = 0;
    count[3] = 0;
    count[CARD_LAST_FACE - 1] = 0;
    count[CARD_LAST_FACE] = 0;
    card = hand;
    for (i = 0; i < CARD_HAND_SIZE; i++) {
        counts[card->mValue]++;
        card++;
    }
    for (i = 0; i < CARD_HAND_SIZE; i++) {
        if (counts[hand->mValue] == 1)
            hand->mState = CARD_DISCARD;
        hand++;
    }
}

int dScMgCard_c::ArrangeHand(dMgCardObj_c *hand) {
    s16 counts[CARD_NUM_FACES];
    Five order;
    s16 i;
    s32 j;
    s32 t;
    s32 n;
    dMgCardObj_c *p;
    s16 *count;
    s32 bestCount;
    s32 nextCount;
    s32 bestFace;
    s32 nextFace;
    bestCount = 0;
    count = (s16 *)(u32)counts;
    count[0] = bestCount;
    count[1] = bestCount;
    count[2] = bestCount;
    count[3] = bestCount;
    count[CARD_LAST_FACE - 1] = bestCount;
    bestFace = CARD_NO_FACE;
    nextCount = bestCount;
    nextFace = bestFace;
    i = bestCount;
    count[CARD_LAST_FACE] = bestCount;
    for (i = 0; i < CARD_HAND_SIZE; i++) {
        s32 idx = hand[i].mValue;
        counts[idx] = (s16)(counts[idx] + 1);
    }
    p = hand;

    for (i = 0; i < CARD_NUM_FACES; i++) {
        s32 v = counts[i];
        if (bestCount <= v) {
            nextCount = bestCount;
            nextFace = bestFace;
            bestCount = v;
            bestFace = i;
        } else if (nextCount <= v) {
            nextCount = v;
            nextFace = i;
        }
    }

    if (bestCount == nextCount) {
        if (bestCount > 1) {
            if (nextCount > 1) {
                p = hand;
                for (t = 0; t < CARD_HAND_SIZE; t++) {
                    s32 c = p->mValue;
                    if (bestFace == c) {
                        break;
                    }
                    if (nextFace == c) {
                        s32 face = nextFace;
                        nextFace = bestFace;
                        bestFace = face;
                        break;
                    }
                    p++;
                }
            }
        }
    }
    order = sCardHandOrder;
    n = CARD_HAND_SIZE - 1;

    {
        do {
            s32 k = 0;
            while (k < n) {
                s32 v1 = order.v[k];
                dMgCardObj_c *ptr1 = &hand[v1];
                s32 u1 = ptr1->mValue;
                s32 next = k + 1;
                s32 v2;
                dMgCardObj_c *ptr2 = &hand[order.v[next]];
                s32 u2 = ptr2->mValue;
                if (u1 == bestFace && bestCount > 1)
                    u1 = CARD_SORT_KEY_BEST;
                else if (u1 == nextFace && nextCount > 1)
                    u1 = CARD_SORT_KEY_NEXT;
                else
                    u1 = 0;
                if (u2 == bestFace && bestCount > 1)
                    u2 = CARD_SORT_KEY_BEST;
                else if (u2 == nextFace && nextCount > 1)
                    u2 = CARD_SORT_KEY_NEXT;
                else
                    u2 = 0;
                if (u1 > u2) {
                    order.v[k] = order.v[next];
                    order.v[next] = v1;
                }

                k++;
            }

            n = n - 1;
        } while (n > 0);
    }

    {
        dMgCardObj_c *q = hand;
        for (j = 0; j < CARD_HAND_SIZE; j++) {
            s32 c = q->mValue;
            if ((bestFace == c && bestCount > 1) || (nextFace == c && nextCount > 1))
                q->mComboFlag = 1;
            else
                q->mComboFlag = 0;
            q++;
        }
    }
    for (j = 0; j < CARD_HAND_SIZE; j++) {
        s32 v = order.v[j];
        dMgCardObj_c *ptr = &hand[v];
        ptr->SetHome(j);
    }

    for (j = 0; j < CARD_HAND_SIZE; j++) {
        if (j != order.v[j]) {
            return 1;
        }
    }

    return 0;
}

void dScMgCard_c::SettleHand(dMgCardObj_c *hand) {
    int i;
    for (i = 0; i < CARD_HAND_SIZE; i++) {
        hand->mState = CARD_SETTLE;
        hand++;
    }
}

void dMgCardObj_c::DealIn(const s32 *src)
{
    Vector2 delta;
    Vector2 step;
    mPos.x = src[0];
    mPos.y = src[1];
    {
        Vector2 *b = &mPos;
        mTarget = *b;
    }
    mPos.y = GetOffscreenY();
    mPos.x = FX32_CONST(128);
    delta.SetDiff(&mTarget, &mPos);
    step.SetScaled(&delta, FX32_CONST(0.0625));
    mStep = step;
    if (mStep.x < 0)
        mStep.x = -mStep.x;
    mLift = 0;
    mLiftFlag = 0;
    mValue = dScMgCard_c::DrawCardValue();
}

void dMgCardObj_c::Redeal()
{
    Vector2 delta;
    Vector2 step;
    mPos = mTarget;
    mPos.y = GetOffscreenY();
    mPos.x = FX32_CONST(128);
    delta.SetDiff(&mTarget, &mPos);
    step.SetScaled(&delta, FX32_CONST(0.0625));
    mStep = step;
    if (mStep.x < 0)
        mStep.x = -mStep.x;
    mState = CARD_IDLE;
    mLift = 0;
    mLiftFlag = 0;
    mFlyDelay = 0;
    mComboFlag = 0;
    mValue = dScMgCard_c::DrawCardValue();
}

void dMgCardObj_c::Update()
{
    int yReached;

    if (mState == CARD_IDLE)
        return;

    if (mState == CARD_FLY_IN) {
        if (mFlyDelay != 0) {
            ApproachLinear2(mFlyDelay, 0, 1);
            return;
        }
        yReached = ApproachLinear(mPos.y, mTarget.y, mStep.y);
        if (ApproachLinear(mPos.x, mTarget.x, mStep.x) != 0 && yReached != 0) {
            Sound::PlayBank2_2D(NCS_SE_MGM_C_TURN_ONLY);
            mState = CARD_IN_HAND;
            mLiftFlag = 1;
        }
    }

    if (mLiftFlag != 0)
        ApproachLinear(mLift, FX32_CONST(4), FX32_CONST(0.125));
    else
        ApproachLinear(mLift, 0, FX32_CONST(0.125));

    {
        int state = mState;
        if (state == CARD_SELECTED) {
            ApproachLinear(mPos.y, mTarget.y - FX32_CONST(16), FX32_CONST(2));
        } else if (state == CARD_DEAL) {
            yReached = ApproachLinear(mPos.y, mTarget.y, mStep.y);
            if (ApproachLinear(mPos.x, mTarget.x, mStep.x) != 0 && yReached != 0) {
                Sound::PlayBank2_2D(NCS_SE_MGM_C_TURN_ONLY);
                mState = CARD_IN_HAND;
                mLiftFlag = 1;
            }
        } else if (state == CARD_IN_HAND) {
            ApproachLinear(mPos.y, mTarget.y, FX32_CONST(4));
        } else if (state == CARD_DISCARD && mLift == 0) {
            int result = GetOffscreenY();
            if (ApproachLinear(mPos.y, result, FX32_CONST(8)) != 0) {
                mPos.x = FX32_CONST(128);
                mState = CARD_AT_DECK;
                mValue = dScMgCard_c::DrawCardValue();
            }
        } else if (state == CARD_FLY_HOME) {
            if (ApproachLinear(mPos.x, mHome.x, FX32_CONST(6)) != 0)
                mState = CARD_HOME;
        } else if (state == CARD_SETTLE) {
            ApproachLinear(mPos.y, FX32_CONST(128), FX32_CONST(6));
        } else if (state == CARD_FLY_OFF) {
            if (ApproachLinear2(mFlyDelay, 0, 1) != 0)
                ApproachLinear(mPos.x, mHome.x, mStep.x);
        }
    }

    if (sCardSwapRequested != 0) {
        if (mState == CARD_SELECTED) {
            mState = CARD_DISCARD;
            mLiftFlag = 0;
        }
        return;
    }
    if (sCardSelectLocked[0] != 0)
        return;

    {
        int touchIndex = gActivePlayerSlot;
        unsigned char touchHeld;
        int touchActive = 0;
        touchHeld = gTouchInfo[touchIndex].held;
        if (touchHeld != 0 && gTouchInfo[touchIndex].edge != 0)
            touchActive = 1;
        if (touchActive == 0)
            return;
        {
            unsigned char state = mState;
            if ((unsigned char)(state + 254) > 1)
                return;
            if (mLift != FX32_CONST(4))
                return;
            {
                int touchDeltaX = gTouchInfo[touchIndex].x - (mPos.x >> 12);
                int touchDeltaY = gTouchInfo[touchIndex].y - (mPos.y >> 12);
                if (touchDeltaX <= CARD_TOUCH_X_MIN - 1)
                    return;
                if (touchDeltaX >= CARD_TOUCH_X_END)
                    return;
                if (touchDeltaY <= -1)
                    return;
                if (touchDeltaY >= CARD_TOUCH_Y_END)
                    return;
                if (state == CARD_IN_HAND) {
                    Sound_PlayBank2_2D(NCS_SE_MGM_C_UP);
                    mState = CARD_SELECTED;
                } else {
                    Sound_PlayBank2_2D(NCS_SE_MGM_C_DOWN);
                    mState = CARD_IN_HAND;
                }
            }
        }
    }
}

void dMgCardObj_c::Render()
{
    int idx;
    unsigned short e;
    if (mState == CARD_IDLE) return;
    idx = (mValue + 1) * CARD_FACE_FRAMES + (mLift >> 12);
    e = sCardFaceSprites[idx];
    Hud_RenderSprite(sCardObjSprites[e], (mPos.x >> 12) + CARD_SPRITE_CENTER, (mPos.y >> 12) + CARD_SPRITE_CENTER, -1, -1);
}

s32 dMgCardObj_c::GetOffscreenY()
{
    return -FX32_CONST(96);
}

void dScMgCard_c::RenderHud()
{
    short state = mState;
    if (state > CARD_ROUND_PAUSE && state < CARD_END_CHECK_CREDITS) {
        int y = CARD_PAYOUT_ROW_BOTTOM_Y;
        int i;
        for (i = 0; i < CARD_NUM_FACES; i++) {
            int highlight = 0;
            if ((i == mDealerHandFace && i == mPlayerHandFace) ||
                (i == mDealerHandFace2 && i == mPlayerHandFace2)) {
                if (mFrameCounter & CARD_HUD_BLINK_BIT) highlight = CARD_HIGHLIGHT_PLAYER; else highlight = CARD_HIGHLIGHT_DEALER;
            } else if (i == mDealerHandFace || i == mDealerHandFace2) {
                if (mFrameCounter & CARD_HUD_BLINK_BIT) highlight = CARD_HIGHLIGHT_DEALER;
            } else if (i == mPlayerHandFace || i == mPlayerHandFace2) {
                if (mFrameCounter & CARD_HUD_BLINK_BIT) highlight = CARD_HIGHLIGHT_PLAYER;
            }
            Hud_RenderSprite(sCardPayoutHighlightSprites[i][highlight], CARD_PAYOUT_X, y, -1, -1);
            y -= CARD_PAYOUT_ROW_STEP;
        }
    }
    if (mState != CARD_ROUND_PICK)
        return;
    if (dScMgCard_c::AllLifted(mArray1) == 0)
        return;
    if (dScMgCard_c::AllInState(mArray1, CARD_IN_HAND) == 0)
        Hud_RenderSprite(sCardHudSprites[0], CARD_HUD_X, CARD_HUD_Y, -1, -1);
    else
        Hud_RenderSprite(sCardHudSprites[1], CARD_HUD_X, CARD_HUD_Y, -1, -1);
}

void dMgCardObj_c::SetHome(s32 n) {
    mHome.x = (n * CARD_ROW_STEP + CARD_ROW_FIRST_X) << 12;
    mHome.y = FX32_CONST(128);
    mState = CARD_FLY_HOME;
}

void dMgCardObj_c::FlyOff() {
    mHome.x = -FX32_CONST(40);
    mHome.y = mPos.y;
    int t = mPos.x;
    s32 ip = FX32_CONST(128) - t;
    mFlyDelay = ip / 0x10000;
    mStep.x = FX32_CONST(16);
    mStep.y = 0;
    mState = CARD_FLY_OFF;
}

s32 dMgDilarCardObj_c::GetOffscreenY()
{
    return -FX32_CONST(96);
}

void dMgDilarCardObj_c::Update()
{
    if (mState == CARD_IDLE)
        return;

    if (mLiftFlag != 0)
        ApproachLinear(mLift, FX32_CONST(4), FX32_CONST(0.125));
    else
        ApproachLinear(mLift, 0, FX32_CONST(0.125));

    u8 state = mState;

    if (state == CARD_DEAL) {
        int r5 = ApproachLinear(mPos.y, mTarget.y, mStep.y);
        int r0 = ApproachLinear(mPos.x, mTarget.x, mStep.x);
        if (r5 == 0)
            return;
        if (r0 != 0)
            mState = CARD_FLY_IN;
        return;
    }

    if (state == CARD_DISCARD && mLift == 0) {
        int v = GetOffscreenY();
        int r0 = ApproachLinear(mPos.y, v, FX32_CONST(8));
        if (r0 == 0)
            return;
        mPos.x = FX32_CONST(128);
        mState = CARD_AT_DECK;
        mValue = dScMgCard_c::DrawCardValue();
        return;
    }

    if (state == CARD_FLY_HOME) {
        int r0 = ApproachLinear(mPos.x, mHome.x, FX32_CONST(6));
        if (r0 != 0)
            mState = CARD_HOME;
        return;
    }

    if (state == CARD_SETTLE) {
        ApproachLinear(mPos.y, FX32_CONST(16), FX32_CONST(6));
        return;
    }

    if (state == CARD_FLY_IN) {
        if (mFlyDelay != 0) {
            ApproachLinear2(mFlyDelay, 0, 1);
            return;
        }
        ApproachLinear(mPos.y, mTarget.y, mStep.y);
        ApproachLinear(mPos.x, mTarget.x, mStep.x);
        return;
    }

    if (state != CARD_FLY_OFF)
        return;

    if (ApproachLinear2(mFlyDelay, 0, 1) == 0)
        return;

    ApproachLinear(mPos.x, mHome.x, mStep.x);
}

void dMgDilarCardObj_c::Render()
{
  int k;
  if(mState==CARD_IDLE) return;
  k = sCardFaceSprites[(mValue + 1) * CARD_FACE_FRAMES + (mLift >> 12)];
  Hud_RenderSprite(sCardObjSprites[k], (mPos.x >> 12) + CARD_SPRITE_CENTER, (mPos.y >> 12) + CARD_SPRITE_CENTER, -1, -1);
}

dMgDilarCardObj_c::~dMgDilarCardObj_c() {}

#pragma push

#pragma auto_inline on
dMgCardObj_c::~dMgCardObj_c() {}
#pragma pop

OamAttr *sCardObjSprites[15] = {sMgCardSprites[0],   sMgCardSprites[1],   sMgCardSprites[2],
                                sMgCardSprites[5],   sMgCardSprites[6],   sMgCardSprites[0xd],
                                sMgCardSprites[0xe], sMgCardSprites[0xb], sMgCardSprites[0xc],
                                sMgCardSprites[7],   sMgCardSprites[8],   sMgCardSprites[9],
                                sMgCardSprites[0xa], sMgCardSprites[3],   sMgCardSprites[4]};

OamAttr sCardPayoutOverlayOam[8] = {
    {0x00cc, 0xc1dc, 0x0008, 0x0000}, {0x80cc, 0x401c, 0x0010, 0x0000},
    {0x80ec, 0x401c, 0x0090, 0x0000}, {0x400c, 0xc1dc, 0x0108, 0x0000},
    {0x800c, 0x401c, 0x0110, 0x0000}, {0x402c, 0x41dc, 0x0188, 0x0000},
    {0x402c, 0x41fc, 0x018c, 0x0000}, {0x002c, 0x001c, 0x0190, 0xffff},
};

OamAttr sCardHudSprite0[22] = {
    {0x40f8, 0x81c0, 0x01c0, 0x0000}, {0x40f8, 0x81e0, 0x01c4, 0x0000},
    {0x40f8, 0x8000, 0x01c8, 0x0000}, {0x40f8, 0x8020, 0x01cc, 0x0000},
    {0x80f0, 0x41b8, 0x0106, 0x0000}, {0x80f0, 0x4040, 0x0108, 0x0000},
    {0x80f0, 0x41d8, 0x0107, 0x0000}, {0x80f0, 0x41e0, 0x0107, 0x0000},
    {0x80f0, 0x41e8, 0x0107, 0x0000}, {0x80f0, 0x41f0, 0x0107, 0x0000},
    {0x80f0, 0x41f8, 0x0107, 0x0000}, {0x80f0, 0x4000, 0x0107, 0x0000},
    {0x80f0, 0x4008, 0x0107, 0x0000}, {0x80f0, 0x4010, 0x0107, 0x0000},
    {0x80f0, 0x4018, 0x0107, 0x0000}, {0x80f0, 0x4020, 0x0107, 0x0000},
    {0x80f0, 0x4028, 0x0107, 0x0000}, {0x80f0, 0x41d0, 0x0107, 0x0000},
    {0x80f0, 0x4030, 0x0107, 0x0000}, {0x80f0, 0x41c8, 0x0107, 0x0000},
    {0x80f0, 0x4038, 0x0107, 0x0000}, {0x80f0, 0x41c0, 0x0107, 0xffff},
};
OamAttr sCardHudSprite1[22] = {
    {0x40f8, 0x81c0, 0x0180, 0x0000}, {0x40f8, 0x81e0, 0x0184, 0x0000},
    {0x40f8, 0x8000, 0x0188, 0x0000}, {0x40f8, 0x8020, 0x018c, 0x0000},
    {0x80f0, 0x41b8, 0x0106, 0x0000}, {0x80f0, 0x4040, 0x0108, 0x0000},
    {0x80f0, 0x41d8, 0x0107, 0x0000}, {0x80f0, 0x41e0, 0x0107, 0x0000},
    {0x80f0, 0x41e8, 0x0107, 0x0000}, {0x80f0, 0x41f0, 0x0107, 0x0000},
    {0x80f0, 0x41f8, 0x0107, 0x0000}, {0x80f0, 0x4000, 0x0107, 0x0000},
    {0x80f0, 0x4008, 0x0107, 0x0000}, {0x80f0, 0x4010, 0x0107, 0x0000},
    {0x80f0, 0x4018, 0x0107, 0x0000}, {0x80f0, 0x4020, 0x0107, 0x0000},
    {0x80f0, 0x4028, 0x0107, 0x0000}, {0x80f0, 0x41d0, 0x0107, 0x0000},
    {0x80f0, 0x4030, 0x0107, 0x0000}, {0x80f0, 0x41c8, 0x0107, 0x0000},
    {0x80f0, 0x4038, 0x0107, 0x0000}, {0x80f0, 0x41c0, 0x0107, 0xffff},
};

OamAttr sCoinBlocksSprite2[1] = {
    {0x80f0, 0x41fc, 0x000f, 0xffff},
};
OamAttr sCoinBlocksSprite1[1] = {
    {0x80f0, 0x41fc, 0x000e, 0xffff},
};
OamAttr sCoinBlocksSprite0[1] = {
    {0x80f0, 0x81f8, 0x0008, 0xffff},
};
