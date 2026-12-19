enum dScMgSlots_AssetId {
    ASSET_D_2D_BADWIZER_NSC_BIN = 0x0001,
    ASSET_D_2D_GRADE_NSC_BIN = 0x0004,
    ASSET_D_2D_MG_BG_PAUSE_NSC_BIN = 0x0067,
    ASSET_D_2D_MG_BG_SLOT_DOWN_NCG_BIN = 0x0072,
    ASSET_D_2D_MG_BG_SLOT_DOWN_NCL_BIN = 0x0073,
    ASSET_D_2D_MG_BG_SLOT_DOWN_NSC_BIN = 0x0074,
    ASSET_D_2D_MG_BG_SLOT_FACE02_NSC_BIN = 0x0075,
    ASSET_D_2D_MG_BG_SLOT_FACE_DOWN_NSC_BIN = 0x0076,
    ASSET_D_2D_MG_BG_SLOT_FACE_NCG_BIN = 0x0077,
    ASSET_D_2D_MG_BG_SLOT_FACE_NCL_BIN = 0x0078,
    ASSET_D_2D_MG_BG_SLOT_FACE_NSC_BIN = 0x0079,
    ASSET_D_2D_MG_BG_SLOT_FACE_NUKI_NSC_BIN = 0x007a,
    ASSET_D_2D_MG_BG_SLOT_GRADE_NCG_BIN = 0x007b,
    ASSET_D_2D_MG_BG_SLOT_SCORE_UP_NSC_BIN = 0x007c,
    ASSET_D_2D_MG_BG_SLOT_UP_NCG_BIN = 0x007d,
    ASSET_D_2D_MG_BG_SLOT_UP_NCL_BIN = 0x007e,
    ASSET_D_2D_MG_BG_SLOT_UP_NSC_BIN = 0x007f,
    ASSET_D_2D_MG_SLOT_FACE_NCG_BIN = 0x00eb,
    ASSET_D_2D_MG_SLOT_FACE_NCL_BIN = 0x00ec,
    ASSET_D_2D_MG_SLOT_NCL_BIN = 0x00f1
};

#define SLOT3_WIN_REEL_DY      0x10
#define SLOT3_FIRST_SYMBOL_X   0x30
#define SLOT3_MATCH_SOUND_MASK 0x3f
#define SLOT3_MATCH_SOUND_AT   0x20

#define SLOT3_STRIP_LENGTH_MID 4
#define SLOT3_STRIP_LENGTH_MAX 5
#define SLOT3_SYMBOLS_DRAWN    4
#define SLOT3_STRIP_LENGTH_MIN 3

#include "minigame/minigame_number.h"
#define SLOT_SYMBOL_WILD       5
#define SLOT1_SYMBOL_OVER      0xd
#define SLOT3_PAYOUT_CENTRE    6
#define SLOT3_PAYOUT_SIDE      3
#define SLOT3_COIN_TIMER       20
#define SLOT3_COIN_RETRIGGER   5
#define SLOT3_LOSS_TICK_1      0x14
#define SLOT3_LOSS_TICK_2      0x28
#define SLOT3_LOSS_TICK_3      0x3c
#define SLOT3_WIN_FRAMES       40
#define SLOT3_LOSS_FRAMES      80
#define SLOT3_REEL_ROW_FIRST_Y 0x40
#define SLOT3_REEL_ROW_H       0x18
#define SLOT3_REEL_ROW_1_Y     (SLOT3_REEL_ROW_FIRST_Y + SLOT3_REEL_ROW_H)
#define SLOT3_REEL_ROW_2_Y     (SLOT3_REEL_ROW_1_Y + SLOT3_REEL_ROW_H)
#define SLOT3_GAME_OVER_FRAMES (2 * SLOT_ONE_SECOND)
#define SLOT_SPRITE_PRIORITY   2
#define SLOT3_REEL_ROW_END_Y   0x88
#define SLOT3_MAX_DIFFICULTY   5
#define SLOT3_FACE_PARTS       3
#define SLOT3_REEL_CENTRE_X    128
#define SLOT3_REEL_ROW_Y       0x60
#define SLOT3_MATCH_BLINK_BIT  0x20
#define SLOT3_MATCH_MARKER_Y   0x4c
#define SLOT3_MATCH_MARKER_DY  0x18
#define SLOT3_WIN_PANEL_Y      0x28
#define SLOT3_WIN_ICON_DX      0x20
#define SLOT3_WIN_LABEL_DX     0x30
#define SLOT3_WIN_NUMBER_DX    0x40
#define SLOT3_LOSS_ICON_X      0x70
#define SLOT3_LOSS_LABEL_X     0x80
#define SLOT3_LOSS_NUMBER_X    0x90
#define SLOT3_LAMP1_X          0x18
#define SLOT3_LAMP1_Y          0x30
#define SLOT3_LAMP2_X          0x40
#define SLOT3_LAMP2_Y          0x10
#define SLOT_LANG_SPRITE_BET   2
#define SLOT3_LANG_SPRITE_WIN_LABEL  13
#define SLOT3_LANG_SPRITE_LOSE_LABEL 14
#define SLOT1_LANG_SPRITE_PAYOUT_LABEL 1
#define SLOT_BG3_PRIORITY      3
#define SLOT3_RESULT_BANNER_START_Y (~0x1b)
#define SLOT_BLINK_FRAMES      72
#define SLOT_BLINK_MASK        7
#define SLOT_MAX_BETS          3
#define SLOT_BET_ICON_X        0xb0
#define SLOT_BET_ICON_PITCH    0x10
#define SLOT_BET_ICON_Y        0xb0
#define SLOT_PAYOUT_TICK_MASK  3
#define SLOT1_BET_PLACE_X      0x90
#define SLOT1_BET_PLACE_W      0x10
#define SLOT1_BET_PLACE_H      8
#define SLOT1_MAX_SPEED_OFFSET 2
#define SLOT1_REEL_ROWS_DRAWN  2
#define SLOT1_REEL_ROW_H       0x40
#define SLOT1_CREDITS_X        0x70
#define SLOT1_CREDITS_Y        0xb0
#define SLOT1_WILD_ROW_Y       0x30
#define SLOT1_MATCH_ROW_Y      0x40
#define SLOT1_PAYOUT_ICON_X    0x18
#define SLOT1_PAYOUT_ICON_PITCH 0x10
#define SLOT1_PAYOUT_LABEL_X   0x50
#define SLOT1_PAYOUT_NUMBER_X  0x60
#define SLOT1_WILD_ICON_SPRITE 0xb
#define SLOT1_SYMBOL_ICON_BASE 6
#define SLOT1_TOUCH_RADIUS     0x20
#define SLOT1_PAYOUT_DELAY_FRAMES 100
#define SLOT1_OVER_PAUSE_FRAMES 10
#define SLOT1_SCENE_WIPE_TYPE  2
#define SLOT1_SCENE_FADE_SCENE 5
#define SLOT1_ALT_REELS_MASK   0xff

#include "minigame/slot_machine_single.h"
#include "nitro/hw/io_registers.h"
#include "nitro/gx/gx_background_control.h"
#include "minigame/slot_machine_triple.h"
#include "audio/sound_player.h"
#include "engine/render/sprite_oam.h"
#include "engine/render/sprite_attributes.h"
#include "minigame/minigame_scene_base.h"
#include "game/game_decls.h"
#include "base_types.h"
#include "game/player/player_controls.h"
#include "minigame/minigame_wipe.h"
#include "nitro/gx/gx_2d.h"
#include "nitro/os/os_cache_ops.h"
#include "nitro/gx/gx_vram_load.h"
#include "engine/math/course_random.h"
#include "nitro/mi/mi_memory_ops.h"
#include "engine/math/calc.h"
#include "game/actor/spawn_params.h"
#include "audio/sound_ids.h"
#include "minigame/minigame_banner_ids.h"
#include "minigame/minigame_limits.h"

#define SLOT_ONE_SECOND       60
#define SLOT_HALF_SECOND      30
#define SLOT_MAX_LEVEL        9998
#define SLOT_BANNER_X         0x80
#define SLOT_TOP_SCREEN_Y_OFFSET 0x20
#define SLOT_BG_PLTT_OFFSET   0x60
#define SLOT_BG_PLTT_BYTES    0x1a0
#define SLOT_SCREEN_BYTES     0x800
#define SLOT_SUB_BG1_SCROLL_X 0x100
#define SLOT_CREDITS_X        0xc
#define SLOT_CREDITS_Y        0xc
#define SLOT_TALLY_X          0xe0
#define SLOT_TALLY_Y          0x14
#define SLOT_PRESS_FRAMES     6

#define SLOT3_SYMBOL_SIZE     0x50
#define SLOT3_START_CREDITS   12
#define SLOT3_BANNER_X        0x80
#define SLOT3_LEVEL_BANNER_Y  0xa8
#define SLOT3_RESULT_BANNER_Y 0xa0
#define SLOT3_MAIN_BANNER_Y   0x60
#define SLOT3_OBJ_PLTT_BYTES  0xe0
#define SLOT3_BLEND_PLANE2    0xc
#define SLOT3_BLEND_EV1       0xc
#define SLOT3_BLEND_EV2       4

#define SLOT1_START_CREDITS   10
#define SLOT1_BANNER_Y        0x40
#define SLOT1_OBJ_PLTT_BYTES  0x40
#define SLOT1_REEL_SCROLL_UNIT 64
#define SLOT1_BG2_PRIORITY    2
#define SLOT1_GRADE_CHAR_OFFSET 0x7800
#define SLOT1_BG1_FILL        0x43e4
#define SLOT1_BLEND_PLANE2    0x1c
#define SLOT1_BLEND_EV1       7
#define SLOT1_BLEND_EV2       9

#define SLOT3_INTRO       0
#define SLOT3_SPIN        1
#define SLOT3_JUDGE       2
#define SLOT3_PAYOUT_WIN  3
#define SLOT3_PAYOUT_NONE 4
#define SLOT3_WAIT        5
#define SLOT3_GAME_OVER   6
#define SLOT3_DONE        7

#pragma defer_codegen off

#define SLOT1_START        0
#define SLOT1_READY        1
#define SLOT1_SPIN_DELAY   2
#define SLOT1_SPIN         3
#define SLOT1_JUDGE        4
#define SLOT1_PAYOUT_DELAY 5
#define SLOT1_PAYOUT       6
#define SLOT1_NO_WIN       7
#define SLOT1_GAME_OVER    8
#define SLOT1_OVER_REEL0   9
#define SLOT1_OVER_PAUSE0  10
#define SLOT1_OVER_REEL1   11
#define SLOT1_OVER_PAUSE1  12
#define SLOT1_OVER_REEL2   13

#define SLOT_REEL_COUNT    3
#define SLOT1_STRIP_LENGTH 21

typedef void (dScMgSlot3_c::*SlotState)();

#define SLOT3_OFF(member) ((int)&((dScMgSlot3_c *)0)->member)

extern "C" {
extern int sMgMainBannerY;
void SetBg1Offset(int a, int b);
int GetGameLanguage(void);
unsigned int LoadCompressedFileAt(int fileID, void *target);
extern unsigned char gMainScreenLayers;
extern void Mg_SubmitScore(int self);
extern int sSlot3ReelStepByStoppedCount[];
void OamRender10_d_s_mg_slots(int b, void *attr, int a2, int a3, int a4, int a5, int a6, int a7,
                              int a8, int a9);
void Hud_RenderSprite(OamAttr *a0, int a1, int a2, int a3, int a4);
extern OamAttr **sSlotLangSprites[];
extern SlotState sSlot3StateTable[];
extern void *LoadFile(int handle);

extern u8 gSubScreenLayers;
extern int gFrameStep;
extern void RenderOamMainScreen(OamAttr *, int, int, int, int);
extern OamAttr sSlotsSlotBlinkSprites[];
extern void Mg_LoseCredits(int c);
void Mg_RenderSubSpriteMtx(OamAttr *a, int b, int c, Matrix2x2 *m);
void Mg_GainCredits(int x);
extern int Mg_GetSavedRecord0(void);
extern int sSlot1ReelPos[][2];
extern OamAttr *sSlot1Sprites[];
unsigned char sSlot1Payouts[8] = {15, 10, 10, 5, 5, 20, 0, 0};
extern void Mg_DrawBigNumber(int a1, int a2, int num, int a4, int a5, int sel, int idx);
extern void Mg_RenderSubSpritePalMtx(void *a0, int a1, int a2, int a3, int a4, Matrix2x2 *a5);
extern void Mg_SaveRecordPair(int a, int b);
extern void Mg_PlayJingle(void *c);
extern int sSlotReelScrollSpeeds[];
extern s16 sSlotMatchBlinkX[][2];
extern s16 sSlotMatchBlinkY[][2];

extern int Mg_RenderSubSpriteScaled(void *a0, int a1, int a2, int a3, int a4, int a5,
                                    unsigned short a6);
}
extern int Sound_PlayIfNotActive(int, int, int, short);

OamAttr sSlot1SymbolIcon0 = {0x00f8, 0x41f8, 0x009e, 0xffff};
OamAttr sSlot1SymbolIcon1 = {0x00f8, 0x41f8, 0x005e, 0xffff};
OamAttr sSlot1SymbolIcon2 = {0x00f8, 0x41f8, 0x00de, 0xffff};
OamAttr sSlot1SymbolIcon3 = {0x00f8, 0x41f8, 0x001e, 0xffff};
OamAttr sSlot1SymbolIcon4 = {0x00f8, 0x41f8, 0x00dc, 0xffff};
OamAttr sSlot1SymbolIcon5 = {0x00f8, 0x41f8, 0x00da, 0xffff};
OamAttr sSlot1GameOverReelSprite = {0x40f0, 0xc1e0, 0x012c, 0xffff};

OamAttr sSlotBetIconSprite = {0x40f7, 0x81f0, 0x00d6, 0xffff};
OamAttr sSlotBetIconLitSprite = {0x40f8, 0x81f0, 0x10d6, 0xffff};
OamAttr *sSlotBetIconSprites[2] = {&sSlotBetIconSprite, &sSlotBetIconLitSprite};

s16 sSlotWildBlinkPos[2][2] = {{0xd8, 0xa0}, {0xd8, 0x88}};

dScMgSlot1_c::~dScMgSlot1_c() {}

dScMgSlot3_c::~dScMgSlot3_c() {}

void dScMgSlot3_c::RestoreScreenFromMenu() {
    G2_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x8800,
                     GX_BG_CHARBASE_0x18000, GX_BG_EXTPLTT_01);
    dScMgBase_c::RestoreScreenFromMenu();
}

void dScMgSlot3_c::SaveScreenForMenu() {
    G2_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x8000,
                     GX_BG_CHARBASE_0x00000, GX_BG_EXTPLTT_01);
    dScMgBase_c::SaveScreenForMenu();
}

void dScMgSlot3_c::InitMainScreenBg() {
    int idx;

    G2_SetBG1Priority(0);
    G2_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x8000,
                     GX_BG_CHARBASE_0x00000, GX_BG_EXTPLTT_01);
    G2_BG1Mosaic(0);

    SetBg1Offset(0, 0);

    gMainScreenLayers &= ~DISPLAY_LAYER_BG1;

    idx = GetGameLanguage();
    LoadCompressedFileAt(sSlotPauseBgNcgByLanguage[idx], G2_GetBG1CharPtr());
    LoadCompressedFileAt(ASSET_D_2D_MG_BG_PAUSE_NSC_BIN, G2_GetBG1ScrPtr());

    G2_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x8800,
                     GX_BG_CHARBASE_0x18000, GX_BG_EXTPLTT_01);
}

void dScMgSlot3_c::ReelDigits(int reelIndex) {
    int symbolIndex = (mReelPos[reelIndex] >> 12) / SLOT3_SYMBOL_SIZE;
    int column;
    for (column = 0; column < SLOT_REEL_COUNT; column++) {
        mResultSymbols[reelIndex][column] = mReelStrip[reelIndex][symbolIndex];
        symbolIndex = (symbolIndex + 1) % mStripLength;
    }
}

void dScMgSlot3_c::StateDone() {}

void dScMgSlot3_c::StateGameOver() {
    if (DecIfAbove0_Byte(&mStateTimer) == 0) {
        mState = SLOT3_DONE;
        Mg_SetSharedState(MG_STATE_GAME_OVER);
        mReelDifficulty = 0;
    }
    if (mStateTimer >= SLOT_ONE_SECOND)
        return;
    mReelWinPos[0] += FX32_CONST(16);
    mReelWinPos[1] -= FX32_CONST(16);
    mReelWinPos[2] += FX32_CONST(16);
}

void dScMgSlot3_c::StateWait() {}

void dScMgSlot3_c::StatePayout() {
    if (DecIfAbove0_Byte(&mStateTimer) == 0) {
        if (mState == SLOT3_PAYOUT_WIN) {
            if (mHudScore < MG_COUNTER_MAX)
                mHudScore += 1;
            if (mHudScore > mBestHudScore)
                mBestHudScore = mHudScore;
            StartRound(MG_STATE_WIN);
        } else {
            if (mCredits <= 0) {
                mStateTimer = SLOT3_GAME_OVER_FRAMES;
                mState = SLOT3_GAME_OVER;
            } else {
                StartRound(MG_STATE_LOSE);
            }
        }
    }

    if (mState == SLOT3_PAYOUT_WIN) {
        if (mStateTimer != SLOT3_COIN_TIMER)
            return;
        if (mPayoutRemaining <= 0)
            return;
        mPayoutRemaining -= 1;
        AddCredits(1);
        Sound::PlayBank2_2D(NCS_SE_MGM_COIN_GET);
        mStateTimer += SLOT3_COIN_RETRIGGER;
        return;
    }

    if (mState != SLOT3_PAYOUT_NONE)
        return;

    {
        unsigned char b = mStateTimer;
        if (b != SLOT3_LOSS_TICK_1 && b != SLOT3_LOSS_TICK_2 && b != SLOT3_LOSS_TICK_3)
            return;
    }

    SubCredits(1);
    Sound::PlayBank2_2D(NCS_SE_MGM_COIN_LOST);
}

void dScMgSlot3_c::StateJudge() {
    unsigned char columnSymbols[3];
    int column;
    int payout;
    int score;
    char *self;

    if (DecIfAbove0_Byte(&mStateTimer) != 0)
        return;

    self = (char *)this;
    for (column = 0; column < SLOT_REEL_COUNT; column++) {
        int reelIndex;
        columnSymbols[column] = ((dScMgSlot3_c *)self)->mResultSymbols[0][column];
        reelIndex = 1;
        do {
            int symbolIndex = (column + (((dScMgSlot3_c *)self)->mReelPos[reelIndex] >> 12) / SLOT3_SYMBOL_SIZE) %
                              ((dScMgSlot3_c *)self)->mStripLength;
            if (columnSymbols[column] !=
                ((dScMgSlot3_c *)self)->mReelStrip[reelIndex][symbolIndex]) {
                columnSymbols[column] = SLOT_SYMBOL_WILD;
                break;
            }
        } while (++reelIndex < SLOT_REEL_COUNT);
        self = (char *)((unsigned)self | (column - column));
    }

    mWinColumn = -1;
    payout = 0;
    {
        int columnIndex;
        for (columnIndex = 0; columnIndex < SLOT_REEL_COUNT; columnIndex++) {
            if (columnSymbols[columnIndex] == mWinSymbol) {
                if (columnIndex == 1) {
                    mWinColumn = columnIndex;
                    payout += SLOT3_PAYOUT_CENTRE;
                } else if (columnIndex == 0 || columnIndex == SLOT_REEL_COUNT - 1) {
                    mWinColumn = columnIndex;
                    payout += SLOT3_PAYOUT_SIDE;
                }
                break;
            }
        }
    }

    score = mHudScore;
    if (payout > 0) {
        mPayoutRemaining = payout;
        mState = SLOT3_PAYOUT_WIN;
        Sound_PlayBank2_2D(NCS_SE_SYS_CORRECT_CHIME);
        mStateTimer = SLOT3_WIN_FRAMES;
        score += 1;
    } else {
        mState = SLOT3_PAYOUT_NONE;
        Sound_PlayBank2_2D(NCS_SE_SYS_BUZZER);
        mStateTimer = SLOT3_LOSS_FRAMES;
    }
    Mg_SubmitScore(score);

    mPromptEnabled = 0;
}

void dScMgSlot3_c::StateSpin() {
    u8 playerSlot;
    int touchPressed;
    int reelIndex;
    touchPressed = 0;
    playerSlot = gActivePlayerSlot;
    if (gTouchInfo[playerSlot].held) {
        if (gTouchInfo[playerSlot].edge) {
            touchPressed = 1;
        }
    }
    if (touchPressed != 0) {
        unsigned int touchY = gTouchInfo[playerSlot].y;
        if (touchY >= SLOT3_REEL_ROW_FIRST_Y && touchY < SLOT3_REEL_ROW_1_Y) {
            if (mReelSpinning[0] == 1)
                mReelSpinning[0] = 0;
        } else if (touchY >= SLOT3_REEL_ROW_1_Y && touchY < SLOT3_REEL_ROW_2_Y) {
            if (mReelSpinning[1] == 1)
                mReelSpinning[1] = 0;
        } else if (touchY >= SLOT3_REEL_ROW_2_Y && touchY < SLOT3_REEL_ROW_END_Y) {
            if (mReelSpinning[2] == 1)
                mReelSpinning[2] = 0;
        }
    }
    for (reelIndex = 0; reelIndex < SLOT_REEL_COUNT; reelIndex++) {
        if (mReelStopped[reelIndex] == 0) {
            int oldSymbol;
            int newSymbol;
            oldSymbol = (mReelPos[reelIndex] >> 12) / SLOT3_SYMBOL_SIZE;
            if (mReelReverse[reelIndex] == 1) {
                mReelPos[reelIndex] -= sSlot3ReelStepByStoppedCount[mStoppedReelCount * SLOT_REEL_COUNT + reelIndex];
                if (mReelPos[reelIndex] < 0)
                    mReelPos[reelIndex] += mReelPeriod;
            } else {
                mReelPos[reelIndex] += sSlot3ReelStepByStoppedCount[mStoppedReelCount * SLOT_REEL_COUNT + reelIndex];
                if (mReelPos[reelIndex] >= mReelPeriod)
                    mReelPos[reelIndex] -= mReelPeriod;
            }
            if (mReelSpinning[reelIndex] == 0) {
                newSymbol = (mReelPos[reelIndex] >> 12) / SLOT3_SYMBOL_SIZE;
                if (newSymbol != oldSymbol) {
                    if (mReelReverse[reelIndex] == 1)
                        mReelPos[reelIndex] = (oldSymbol * SLOT3_SYMBOL_SIZE) << 12;
                    else
                        mReelPos[reelIndex] = (newSymbol * SLOT3_SYMBOL_SIZE) << 12;
                    ReelDigits(reelIndex);
                    mReelStopped[reelIndex] = 1;
                    mStoppedReelCount++;
                    mFrameCounter = 0;
                    Sound::PlayBank2_2D(NCS_SE_MGM_MSLOT_STOP);
                }
            }
        }
    }
    mSpinSoundHandle = Sound_PlayIfNotActive(mSpinSoundHandle, NCS_SEQARC_SYSTEM, NCS_SE_MGM_MSLOT_DRUM, 0);
    if (mStoppedReelCount >= (unsigned)SLOT_REEL_COUNT) {
        mStateTimer = SLOT_HALF_SECOND;
        mState = SLOT3_JUDGE;
    }
}

extern "C" {
void Mg_ShowBanner(int c, int a1, int a2, int a3, int arg5, short arg6);
void FreeGfxSlotsById(int arg);
}

void dScMgSlot3_c::StateIntro() {
    if (mReelDrawY == SLOT3_SYMBOL_SIZE) {
        mMascot.LookAt(0);
        Mg_ShowBanner(MG_BANNER_LEVEL, SLOT3_BANNER_X, SLOT3_LEVEL_BANNER_Y, 1, -1, MG_BANNER_STYLE_AUTO);
    }

    if (mReelDrawY > 0) {
        mReelDrawY -= 1;
        if (mReelDrawY != 0)
            return;
        mWinSymbol = mNextWinSymbol;
        mMascot.StopLooking();
        return;
    }

    mStateTimer -= 1;
    if (mStateTimer != 0)
        return;

    FreeGfxSlotsById(MG_BANNER_NONE);

    if (mPromptBlinkCount == 0) {
        mPromptEnabled = 1;
        mPromptBlinkCount = 1;
        mPromptBlinkTimer = 0;
    }
    mState++;
}

void dScMgSlot3_c::StartRound(int mode) {
    if (mode == MG_STATE_RETRY_PROMPT || mode == MG_STATE_GAME_OVER) {
        mCredits = SLOT3_START_CREDITS;
        mCreditsShown = mCredits;
        mLevel = mReelDifficulty;
        if (mLevel > SLOT_MAX_LEVEL) {
            mLevel = SLOT_MAX_LEVEL;
        }
        mHudScore = 0;
        Mg_SubmitScore(mHudScore);
        Mg_ShowBanner(MG_BANNER_LEVEL, SLOT3_BANNER_X, SLOT3_LEVEL_BANNER_Y, 1, -1, MG_BANNER_STYLE_AUTO);
    } else if (mode == MG_STATE_WIN) {
        if (mReelDifficulty < SLOT3_MAX_DIFFICULTY) {
            mReelDifficulty += 1;
        }
        mLevel += 1;
        if (mLevel > SLOT_MAX_LEVEL) {
            mLevel = SLOT_MAX_LEVEL;
        }
    }

    if (mode == MG_STATE_RETRY_PROMPT || mode == MG_STATE_GAME_OVER || mode == MG_STATE_WIN) {
        int v;
        int v2;
        int i;
        int j;
        u8 k;
        int m;

        v = mReelDifficulty;
        if (v <= 0) {
            mStripLength = SLOT3_STRIP_LENGTH_MIN;
        } else if (v <= 2) {
            mStripLength = SLOT3_STRIP_LENGTH_MID;
        } else {
            mStripLength = SLOT3_STRIP_LENGTH_MAX;
        }

        v2 = mReelDifficulty;
        if (v2 <= 0 || v2 == 1 || v2 == 3) {
            mReelReverse[0] = 0;
            mReelReverse[1] = 1;
            mReelReverse[2] = 0;
        } else if (v2 == 2 || v2 == 4) {
            mReelReverse[0] = 1;
            mReelReverse[1] = 0;
            mReelReverse[2] = 1;
        } else {
            for (i = 0; i < SLOT_REEL_COUNT; i++) {
                if ((u8)(((u32)RandomIntInternal(&gActorRng.value) >> 16) & 1)) {
                    mReelReverse[i] = 1;
                } else {
                    mReelReverse[i] = 0;
                }
            }
        }

        mNextWinSymbol = ((u32)RandomIntInternal(&gActorRng.value) >> 16) % mStripLength;
        if (mode != MG_STATE_WIN) {
            mReelDrawY = 0;
            mWinSymbol = mNextWinSymbol;
        } else {
            mReelDrawY = SLOT3_SYMBOL_SIZE;
            Sound_PlayBank2_2D(NCS_SE_MGM_MSLOT_CHANGE);
        }

        for (j = 0; j < SLOT_REEL_COUNT; j++) {
            for (k = 0; k < mStripLength; k++) {
                if (j == 1) {
                    mReelStrip[1][k] = mStripLength - k - 1;
                } else {
                    mReelStrip[j][k] = k;
                }
            }
        }
        mReelPeriod = (mStripLength * SLOT3_SYMBOL_SIZE) << 12;
    }

    {
        int j2;
        int k2;
        int m2;
        for (j2 = 0; j2 < SLOT_REEL_COUNT; j2++) {
            mReelSpinning[j2] = 1;
            mReelStopped[j2] = 0;
            for (k2 = 0; k2 < SLOT_REEL_COUNT; k2++) {
                mResultSymbols[j2][k2] = mStripLength;
            }
        }
        for (m2 = 0; m2 < SLOT_REEL_COUNT; m2++) {
            mReelWinPos[m2] = 0;
        }
        mStoppedReelCount = 0;
        mStateTimer = SLOT_ONE_SECOND;
        mState = SLOT3_INTRO;
        mWinColumn = -1;
        mPayoutRemaining = 0;
    }
}

#pragma opt_strength_reduction off

s32 dScMgSlot3_c::Render() {
    char *c = (char *)this;
    int i;

    Camera_InitSlotsView(&mCamera);
    mMascot.Draw();

    if (mReelDrawY > 0) {
        for (i = 0; i < SLOT3_FACE_PARTS; i++) {
            OAM::Render(0, sSlot3FaceSprites[mWinSymbol * SLOT3_FACE_PARTS + i], SLOT3_REEL_CENTRE_X, mReelDrawY + SLOT3_WIN_REEL_DY, -1, SLOT_SPRITE_PRIORITY,
                        FX32_CONST(1), FX32_CONST(1), 0, 1);
        }
        for (i = 0; i < SLOT3_FACE_PARTS; i++) {
            OAM::Render(0, sSlot3FaceSprites[mNextWinSymbol * SLOT3_FACE_PARTS + i], SLOT3_REEL_CENTRE_X, mReelDrawY + SLOT3_REEL_ROW_Y, -1, SLOT_SPRITE_PRIORITY,
                        FX32_CONST(1), FX32_CONST(1), 0, 1);
        }
    } else {
        for (i = 0; i < SLOT3_FACE_PARTS; i++) {
            OAM::Render(0, sSlot3FaceSprites[mWinSymbol * SLOT3_FACE_PARTS + i], SLOT3_REEL_CENTRE_X, SLOT3_REEL_ROW_Y, -1, SLOT_SPRITE_PRIORITY, FX32_CONST(1), FX32_CONST(1), 0,
                        1);
        }
    }

    if (mState != SLOT3_DONE) {
        if (mState == SLOT3_GAME_OVER) {
            int i2, j2;
            char *p = c;
            for (i2 = 0; i2 < SLOT_REEL_COUNT; i2++) {
                int y;
                for (j2 = 0, y = SLOT3_FIRST_SYMBOL_X; j2 < SLOT_REEL_COUNT; j2++) {
                    Hud_RenderSprite(
                        sSlot3FaceSprites[((dScMgSlot3_c *)(p + j2))->mResultSymbols[0][0] * SLOT3_FACE_PARTS +
                                          i2],
                        y - (*(int *)((int)c + i2 * 4 + SLOT3_OFF(mReelWinPos)) >> 12), SLOT3_REEL_ROW_Y, -1,
                        -1);
                    y += SLOT3_SYMBOL_SIZE;
                }
                p += SLOT_REEL_COUNT;
            }
        } else {
            char *p = c;
            int row, rem;
            int i2, j2;
            for (i2 = 0; i2 < SLOT_REEL_COUNT; i2++) {
                int a = *(int *)(((int)c + i2 * 4 + SLOT3_OFF(mReelPos))) >> 12;
                int y;
                row = a / SLOT3_SYMBOL_SIZE;
                rem = a % SLOT3_SYMBOL_SIZE;
                for (j2 = 0, y = SLOT3_FIRST_SYMBOL_X; j2 < SLOT3_SYMBOLS_DRAWN; j2++) {
                    Hud_RenderSprite(
                        sSlot3FaceSprites[((dScMgSlot3_c *)(p + row))->mReelStrip[0][0] * SLOT3_FACE_PARTS + i2],
                        y - rem, SLOT3_REEL_ROW_Y, -1, -1);
                    row = (row + 1) % mStripLength;
                    y += SLOT3_SYMBOL_SIZE;
                }
                p += SLOT3_STRIP_LENGTH_MAX;
            }
        }
    }

    if (mStoppedReelCount < SLOT_REEL_COUNT && (mFrameCounter & SLOT3_MATCH_BLINK_BIT)) {
        int slot = SLOT_REEL_COUNT;
        int ok = 1;
        int i3, j3;
        char *p = c;
        for (i3 = 0; i3 < SLOT_REEL_COUNT; i3++) {
            if (mReelStopped[i3] != 0) {
                if (slot < SLOT_REEL_COUNT) {
                    if (mWinSymbol != ((dScMgSlot3_c *)(p + slot))->mResultSymbols[0][0])
                        ok = 0;
                } else {
                    u8 t = mWinSymbol;
                    for (j3 = 0; j3 < SLOT_REEL_COUNT; j3++) {
                        if (t == ((dScMgSlot3_c *)(p + j3))->mResultSymbols[0][0]) {
                            slot = j3;
                            break;
                        }
                        if (j3 == SLOT_REEL_COUNT - 1)
                            ok = 0;
                    }
                }
            }
            if (ok == 0)
                break;
            p += SLOT_REEL_COUNT;
        }
        if (ok != 0 && slot < SLOT_REEL_COUNT) {
            int count = 0;
            int i4;
            int y = SLOT3_MATCH_MARKER_Y;
            for (i4 = 0; i4 < SLOT_REEL_COUNT; i4++) {
                if (mReelStopped[i4] != 0) {
                    Hud_RenderSprite(&sSlot3MatchMarkerSprite, slot * SLOT3_SYMBOL_SIZE + SLOT3_FIRST_SYMBOL_X, y, -1, -1);
                    count++;
                }
                y += SLOT3_MATCH_MARKER_DY;
            }
            if ((mFrameCounter & SLOT3_MATCH_SOUND_MASK) == SLOT3_MATCH_SOUND_AT) {
                Sound::PlayBank2_2D(count > 1 ? NCS_SE_MGM_MSLOT_REACH2 : NCS_SE_MGM_MSLOT_REACH1);
            }
        }
    }

    DrawCredits(SLOT_CREDITS_X, SLOT_CREDITS_Y, 0);
    DrawScoreTally(SLOT_TALLY_X, SLOT_TALLY_Y, 1);

    if (mState == SLOT3_PAYOUT_WIN && mWinColumn >= 0) {
        Mg_RenderSubSpriteMtx(sSlotLangSprites[GetGameLanguage()][SLOT_LANG_SPRITE_BET], mWinColumn * SLOT3_SYMBOL_SIZE + SLOT3_WIN_ICON_DX,
                              SLOT3_WIN_PANEL_Y, 0);
        Mg_RenderSubSpriteMtx(sSlotLangSprites[GetGameLanguage()][SLOT3_LANG_SPRITE_WIN_LABEL], mWinColumn * SLOT3_SYMBOL_SIZE + SLOT3_WIN_LABEL_DX,
                              SLOT3_WIN_PANEL_Y, 0);
        if (mWinColumn == 1) {
            Mg_DrawBigNumber(mWinColumn * SLOT3_SYMBOL_SIZE + SLOT3_WIN_NUMBER_DX, SLOT3_WIN_PANEL_Y, SLOT3_PAYOUT_CENTRE, 0, 0, MG_BIGNUM_CENTRE, MG_BIGNUM_SET_20);
        } else {
            Mg_DrawBigNumber(mWinColumn * SLOT3_SYMBOL_SIZE + SLOT3_WIN_NUMBER_DX, SLOT3_WIN_PANEL_Y, SLOT3_PAYOUT_SIDE, 0, 0, MG_BIGNUM_CENTRE, MG_BIGNUM_SET_20);
        }
    } else if (mState == SLOT3_PAYOUT_NONE && mWinColumn < 0) {
        Mg_RenderSubSpriteMtx(sSlotLangSprites[GetGameLanguage()][SLOT_LANG_SPRITE_BET], SLOT3_LOSS_ICON_X, SLOT3_WIN_PANEL_Y, 0);
        Mg_RenderSubSpriteMtx(sSlotLangSprites[GetGameLanguage()][SLOT3_LANG_SPRITE_LOSE_LABEL], SLOT3_LOSS_LABEL_X, SLOT3_WIN_PANEL_Y, 0);
        Mg_DrawBigNumber(SLOT3_LOSS_NUMBER_X, SLOT3_WIN_PANEL_Y, 3, 0, 0, MG_BIGNUM_CENTRE, MG_BIGNUM_SET_40);
    }

    Mg_RenderMainSpriteScaled(sSlotLamp1Sprite, SLOT3_LAMP1_X, SLOT3_LAMP1_Y, -1, 0, FX32_CONST(1.0), mLamp1Angle);
    Mg_RenderMainSpriteScaled(sSlotLamp2Sprite, SLOT3_LAMP2_X, SLOT3_LAMP2_Y, -1, 0, FX32_CONST(1.0), mLamp2Angle);

    return 1;
}

#pragma opt_strength_reduction on

s32 dScMgSlot3_c::Behavior() {
    int i;
    u8 lightsOn;

    (this->*sSlot3StateTable[mState])();

    mFrameCounter++;
    mMascot.Update();

    for (i = 0; i < SLOT_REEL_COUNT; i++) {
        if (mState == SLOT3_SPIN) {
            mLamp1Angle -= DEG(2.8125);
            mLamp2Angle -= DEG(5.625);
            break;
        }
    }

    lightsOn = ((unsigned int)RandomIntInternal(&gActorRng.value) >> 16) & 1;
    if (lightsOn)
        gMainScreenLayers |= DISPLAY_LAYER_BG1;
    else
        gMainScreenLayers &= ~DISPLAY_LAYER_BG1;

    return 1;
}

s32 dScMgSlot3_c::InitResources() {
    G2_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x8800,
                     GX_BG_CHARBASE_0x18000, GX_BG_EXTPLTT_01);
    G2_BG1Mosaic(0);
    G2_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9000,
                         GX_BG_CHARBASE_0x18000);
    G2_BG2Mosaic(0);
    G2_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xa000,
                         GX_BG_CHARBASE_0x18000);
    G2_BG3Mosaic(0);

    G2_SetBG0Priority(0);
    G2_SetBG1Priority(0);
    G2_SetBG2Priority(1);
    G2_SetBG3Priority(SLOT_BG3_PRIORITY);

    LoadCompressedFileAt(ASSET_D_2D_MG_BG_SLOT_FACE_NCG_BIN, (void *)G2_GetBG3CharPtr());

    {
        void *h = LoadFile(ASSET_D_2D_MG_BG_SLOT_FACE_NCL_BIN);
        GX_LoadBGPltt(h, SLOT_BG_PLTT_OFFSET, SLOT_BG_PLTT_BYTES);
        GXS_LoadBGPltt(h, SLOT_BG_PLTT_OFFSET, SLOT_BG_PLTT_BYTES);
        Deallocate(h);
    }

    LoadCompressedFileAt(ASSET_D_2D_MG_BG_SLOT_FACE02_NSC_BIN, G2_GetBG1ScrPtr());
    LoadCompressedFileAt(ASSET_D_2D_MG_BG_SLOT_FACE_NUKI_NSC_BIN, G2_GetBG2ScrPtr());

    {
        void *h = LoadFile(ASSET_D_2D_MG_BG_SLOT_FACE_NSC_BIN);
        GX_LoadBG3Scr(h, 0, SLOT_SCREEN_BYTES);
        Deallocate(h);
    }

    LoadCompressedFileAt(ASSET_D_2D_MG_SLOT_FACE_NCG_BIN, G2_GetOBJCharPtr());

    gMainScreenLayers = DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG1 | DISPLAY_LAYER_BG2 |
                        DISPLAY_LAYER_BG3 | DISPLAY_LAYER_OBJ;
    G2S_SetBG2Priority(SLOT_BG3_PRIORITY);
    G2S_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9000,
                          GX_BG_CHARBASE_0x18000);
    G2S_BG2Mosaic(0);

    LoadCompressedFileAt(ASSET_D_2D_MG_BG_SLOT_FACE_NCG_BIN, G2S_GetBG2CharPtr());
    LoadCompressedFileAt(ASSET_D_2D_MG_BG_SLOT_FACE_DOWN_NSC_BIN, G2S_GetBG2ScrPtr());
    LoadCompressedFileAt(ASSET_D_2D_MG_SLOT_FACE_NCG_BIN, G2S_GetOBJCharPtr());

    {
        void *h = LoadFile(ASSET_D_2D_MG_SLOT_FACE_NCL_BIN);
        DC_FlushRange(h, SLOT3_OBJ_PLTT_BYTES);
        GX_LoadOBJPltt(h, 0, SLOT3_OBJ_PLTT_BYTES);
        GXS_LoadOBJPltt(h, 0, SLOT3_OBJ_PLTT_BYTES);
        Deallocate(h);
    }

    gSubScreenLayers = DISPLAY_LAYER_BG2 | DISPLAY_LAYER_OBJ;
    G2_SetBlendAlpha(0, SLOT3_BLEND_PLANE2, SLOT3_BLEND_EV1, SLOT3_BLEND_EV2);

    mMascot.Load();
    Camera_InitSlotsView(&mCamera);

    mReelDifficulty = mLevel;

    StartRound(MG_STATE_RETRY_PROMPT);

    mWinSymbol = mNextWinSymbol;
    mReelDrawY = 0;

    for (int i = 0; i < SLOT_REEL_COUNT; i++) {
        u32 rnd = RandomIntInternal(&gActorRng.value);
        u32 divisor = mStripLength;
        u32 val = (rnd >> 16) % divisor;
        mReelPos[i] = val * FX32_CONST(SLOT3_SYMBOL_SIZE);
    }

    sMgWinBannerX = SLOT_BANNER_X;
    sMgWinBannerY = SLOT3_RESULT_BANNER_Y;
    sMgLoseBannerX = SLOT_BANNER_X;
    sMgLoseBannerY = SLOT3_RESULT_BANNER_Y;
    sMgMainBannerX = SLOT_BANNER_X;
    sMgMainBannerY = SLOT3_MAIN_BANNER_Y;
    sMgResultsBannerX = SLOT_BANNER_X;
    sMgResultsBannerY = SLOT3_RESULT_BANNER_START_Y;

    Mg_SetTopScreenYOffset(SLOT_TOP_SCREEN_Y_OFFSET);

    gFrameStep = 1;

    mLamp1Angle = 0;
    mLamp2Angle = 0;
    return 1;
}

inline dScMgSlot3_c::dScMgSlot3_c() {}

void *dScMgSlot3_c_classInit(void) {
    return new dScMgSlot3_c;
}

BaseSpawnInfo<void> g_profile_MG_SLOT3 = {dScMgSlot3_c_classInit, 365, 365};

void SlotLamp::Start() {
    mTimer = SLOT_BLINK_FRAMES;
    mOn = 1;
    gSubScreenLayers |= DISPLAY_LAYER_BG1;
}

void SlotLamp::Tick() {
    if (mTimer <= 0)
        return;
    mTimer -= 1;
    if ((mTimer & SLOT_BLINK_MASK) != 0)
        return;
    mOn ^= 1;
    if (mOn != 0)
        gSubScreenLayers |= DISPLAY_LAYER_BG1;
    else
        gSubScreenLayers &= ~DISPLAY_LAYER_BG1;
}

void SlotLamp::Clear() {
    mTimer = 0;
    mOn = 0;
}

void SlotBlink::Start(s16 x, s16 y) {
    mX = x;
    mY = y;
    mTimer = SLOT_BLINK_FRAMES;
    mVisible = 1;
}

void SlotBlink::Draw() {
    if (mVisible == 0)
        return;
    RenderOamMainScreen(sSlotsSlotBlinkSprites, mX, mY, -1, -1);
}

void SlotBlink::Tick() {
    if (mTimer <= 0)
        return;
    mTimer -= 1;
    if ((mTimer & SLOT_BLINK_MASK) == 0) {
        mVisible ^= 1;
    }
}

void SlotBlink::Clear() {
    mTimer = 0;
    mVisible = 0;
}

struct SlotBetIcon {
    u8 mIcon[0x1c];
    s32 mBetCount;
    s32 mPayoutTicks;
};
typedef char SlotBetIcon_size_must_be_0x24[sizeof(SlotBetIcon) == 0x24 ? 1 : -1];
#define BET_ICON(p) ((SlotBetIcon *)(p))

void dScMgSlot1_c::betIcon_c::ArmPayout(int value) {
    BET_ICON(this)->mPayoutTicks = (BET_ICON(this)->mBetCount * value) << 2;
}

void dScMgSlot1_c::betIcon_c::OnTouch() {
    void *scene;
    int count;
    unsigned int sid;

    if (BET_ICON(this)->mBetCount >= SLOT_MAX_BETS) {
        return;
    }
    if (mOn != 0) {
        return;
    }
    scene = gMgScene;
    count = (scene != 0) ? ((dScMgBase_c *)scene)->mCredits : 0;
    if (count <= 0) {
        return;
    }
    BET_ICON(this)->mBetCount += 1;
    Mg_LoseCredits(1);
    this->Press();
    sid = NCS_SE_MGM_SLOT_BET;
    Sound::PlayBank2_2D(sid);
}

void dScMgSlot1_c::betIcon_c::Reset() {
    BET_ICON(this)->mBetCount = 0;
    BET_ICON(this)->mPayoutTicks = 0;
    if (mTouchKind >= 1)
        mReady = 1;
}

void dScMgSlot1_c::betIcon_c::Render() {
    OAM::RenderSub(sSlotBetIconSprites[mOn], mX, mY, -1, 1);
    int i;
    for (i = 0; i < BET_ICON(this)->mBetCount; i++) {
        Mg_RenderSubSpriteMtx(sSlotLangSprites[GetGameLanguage()][SLOT_LANG_SPRITE_BET], SLOT_BET_ICON_X + i * SLOT_BET_ICON_PITCH, SLOT_BET_ICON_Y, 0);
    }
}

void dScMgSlot1_c::betIcon_c::Behavior() {
    int val;
    if (this->TouchArea_Update(-1))
        OnTouch();
    val = BET_ICON(this)->mPayoutTicks;
    if (val != 0) {
        if ((val & SLOT_PAYOUT_TICK_MASK) == 0) {
            Mg_GainCredits(1);
            Sound::PlayBank2_2D(NCS_SE_MGM_COIN_GET);
        }
        BET_ICON(this)->mPayoutTicks -= 1;
    }
    dThIcon_c::Behavior();
}

void dScMgSlot1_c::betIcon_c::Place() {
    dThIcon_c::Place(1, SLOT1_BET_PLACE_X, SLOT_BET_ICON_Y, SLOT1_BET_PLACE_W, SLOT1_BET_PLACE_H);
    mPressTime = SLOT_PRESS_FRAMES;
}

void dScMgSlot1_c::CloseMenu() {
    dScMgBase_c::CloseMenu();
    SetSubBg1Offset(SLOT_SUB_BG1_SCROLL_X, 0);
}

void dScMgSlot1_c::OpenMenu() {
    SetSubBg1Offset(0, 0);
    dScMgBase_c::OpenMenu();
}

int dScMgSlot1_c::SlotReels_CheckStopped() {
    int matches;
    int matchedSymbol;
    int reelIndex;

    mWildCount = 0;
    matches = 1;
    for (reelIndex = 0; reelIndex < SLOT_REEL_COUNT; reelIndex++) {
        if (mReelStrip[reelIndex][mSymbolIndex[reelIndex]] == SLOT_SYMBOL_WILD) {
            mWildCount++;
        } else {
            matchedSymbol = mReelStrip[reelIndex][mSymbolIndex[reelIndex]];
            break;
        }
    }
    if (mWildCount >= SLOT_REEL_COUNT) {
        matchedSymbol = SLOT_SYMBOL_WILD;
    } else if (reelIndex < SLOT_REEL_COUNT - 1) {
        for (reelIndex = reelIndex + 1; reelIndex < SLOT_REEL_COUNT; reelIndex++) {
            u8 symbol = mReelStrip[reelIndex][mSymbolIndex[reelIndex]];
            if (symbol == SLOT_SYMBOL_WILD) {
                mWildCount++;
            } else if (matchedSymbol != symbol) {
                matches = 0;
            }
        }
    }
    if (matches) {
        if (mSpeedTableOffset < SLOT1_MAX_SPEED_OFFSET) {
            mSpeedTableOffset += 1;
        }
        mMatchedSymbol = matchedSymbol;
    }
    return matches;
}

void dScMgSlot1_c::InitHud() {
    mPrevMatchedSymbol = -1;
    mUnusedFlag = 1;
    mSpeedTableOffset = 0;
    mCredits = Mg_GetSavedRecord0();
    mCreditsShown = mCredits;
}

void dScMgSlot1_c::StartRound(int i) {
    if (i == MG_STATE_WIN) {
        mPrevMatchedSymbol = mMatchedSymbol;
    } else if (i == MG_STATE_RETRY_PROMPT) {
        InitHud();
    }
    mBetIcon.Reset();
    mState = SLOT1_START;
}

s32 dScMgSlot1_c::Render() {
    int i, pos, drawY, j;
    unsigned char wildCount;
    for (i = 0; i < SLOT_REEL_COUNT; i++) {
        pos = mSymbolIndex[i];
        drawY = sSlot1ReelPos[i][1] - ((s32)mReelScroll[i] >> 12);
        for (j = 0; j < SLOT1_REEL_ROWS_DRAWN; j++) {
            Hud_RenderSprite(sSlot1Sprites[mReelStrip[i][pos]], sSlot1ReelPos[i][0], drawY, -1, SLOT_BG3_PRIORITY);
            pos--;
            drawY += SLOT1_REEL_ROW_H;
            if (pos < 0)
                pos += SLOT1_STRIP_LENGTH;
        }
    }
    mBetIcon.Render();
    Mg_DrawBigNumber(SLOT1_CREDITS_X, SLOT1_CREDITS_Y, mCredits, 0, 1, MG_BIGNUM_END, MG_BIGNUM_SET_20);
    if (mState >= SLOT1_PAYOUT_DELAY && (mHasMatch != 0 || (mWildCount != 0 && mWildCount < SLOT_REEL_COUNT))) {
        wildCount = mWildCount;
        if (wildCount != 0 && wildCount < SLOT_REEL_COUNT) {
            i = 0;
            if ((int)wildCount > 0) {
                pos = SLOT1_PAYOUT_ICON_X;
                do {
                    Mg_RenderSubSpriteScaled(sSlot1Sprites[SLOT1_WILD_ICON_SPRITE], pos, SLOT1_WILD_ROW_Y, -1, SLOT_SPRITE_PRIORITY, FX32_CONST(1.0), 0);
                    pos += SLOT1_PAYOUT_ICON_PITCH;
                    i++;
                } while (i < mWildCount);
            }
            Mg_RenderSubSpritePalMtx(sSlotLangSprites[GetGameLanguage()][SLOT1_LANG_SPRITE_PAYOUT_LABEL], SLOT1_PAYOUT_LABEL_X, SLOT1_WILD_ROW_Y, -1, SLOT_SPRITE_PRIORITY, 0);
            Mg_DrawBigNumber(SLOT1_PAYOUT_NUMBER_X, SLOT1_WILD_ROW_Y, mWildCount * 2, 0, SLOT_SPRITE_PRIORITY, MG_BIGNUM_START, MG_BIGNUM_SET_20);
        }
        if (mHasMatch != 0) {
            i = 0;
            pos = SLOT1_PAYOUT_ICON_X;
            for (; i < SLOT_REEL_COUNT; i++) {
                Mg_RenderSubSpriteScaled(sSlot1Sprites[mMatchedSymbol + SLOT1_SYMBOL_ICON_BASE], pos, SLOT1_MATCH_ROW_Y, -1, SLOT_SPRITE_PRIORITY,
                                         FX32_CONST(1.0), 0);
                pos += SLOT1_PAYOUT_ICON_PITCH;
            }
            Mg_RenderSubSpritePalMtx(sSlotLangSprites[GetGameLanguage()][SLOT1_LANG_SPRITE_PAYOUT_LABEL], SLOT1_PAYOUT_LABEL_X, SLOT1_MATCH_ROW_Y, -1, SLOT_SPRITE_PRIORITY, 0);
            Mg_DrawBigNumber(SLOT1_PAYOUT_NUMBER_X, SLOT1_MATCH_ROW_Y, sSlot1Payouts[mMatchedSymbol], 0, SLOT_SPRITE_PRIORITY, MG_BIGNUM_START, MG_BIGNUM_SET_20);
        }
    }
    mMatchBlink.Draw();
    mWildBlink.Draw();
    return 1;
}

s32 dScMgSlot1_c::Behavior() {
    int i;

    switch (mState) {
    case SLOT1_START:
        for (i = 0; i < SLOT_REEL_COUNT; i++) {
            mReelSpinning[i] = 1;
        }
        mStoppedReelCount = 0;
        mHasMatch = 0;
        mWildCount = 0;
        mState = SLOT1_READY;
        mBetIcon.OnTouch();
        if (mPromptBlinkCount == 0) {
            mPromptEnabled = 1;
            mPromptBlinkCount = 1;
            mPromptBlinkTimer = 0;
        }
        mStateTimer = SLOT_ONE_SECOND;
        break;
    case SLOT1_READY:
        if (DecIfAbove0_Byte(&mStateTimer) == 0) {
            Sound::PlayBank2_2D(NCS_SE_MGM_SLOT_START);
            mStateTimer = SLOT_HALF_SECOND;
            mState = SLOT1_SPIN_DELAY;
        }
        break;
    case SLOT1_SPIN_DELAY:
        if (DecIfAbove0_Byte(&mStateTimer) == 0) {
            mState = SLOT1_SPIN;
        }
        break;
    case SLOT1_SPIN: {
        int moving = 0;
        for (i = 0; i < SLOT_REEL_COUNT; i++) {
            if (mReelSpinning[i] == 1 || mReelScroll[i] != 0) {
                moving++;
                mReelScroll[i] -= sSlotReelScrollSpeeds[mSpeedTableOffset + i];
                if ((int)mReelScroll[i] < 0) {
                    if (mReelSpinning[i] == 1) {
                        mSymbolIndex[i]++;
                        mSymbolIndex[i] %= SLOT1_STRIP_LENGTH;
                        mReelScroll[i] += FX32_CONST(SLOT1_REEL_SCROLL_UNIT);
                    } else {
                        mReelScroll[i] = 0;
                    }
                }
            }
        }
        if (moving != 0) {
            mSpinSoundHandle = Sound_PlayIfNotActive(mSpinSoundHandle, NCS_SEQARC_SYSTEM, NCS_SE_MGM_SLOT_DRUM, 0);
        }
        if (mStoppedReelCount < SLOT_REEL_COUNT) {
            int hit = 0;
            u8 idx = gActivePlayerSlot;
            if (gTouchInfo[idx].held != 0) {
                if (gTouchInfo[idx].edge != 0) {
                    hit = 1;
                }
            }
            if (hit != 0) {
                for (i = 0; i < SLOT_REEL_COUNT; i++) {
                    if (mReelSpinning[i] == 1) {
                        int dx = gTouchInfo[idx].x - sSlot1ReelPos[i][0];
                        int dy = gTouchInfo[idx].y - sSlot1ReelPos[i][1];
                        if (dx <= SLOT1_TOUCH_RADIUS && dx >= -SLOT1_TOUCH_RADIUS && dy <= SLOT1_TOUCH_RADIUS && dy >= -SLOT1_TOUCH_RADIUS) {
                            mReelSpinning[i] = 0;
                            mStoppedReelCount++;
                            if (mBetIcon.mReady != 0) {
                                mBetIcon.mReady = 0;
                                Mg_SaveRecordPair(mCredits, mHudScore);
                            }
                            PlayBank2AtScreenX(NCS_SE_MGM_SLOT_STOP, sSlot1ReelPos[i][0] << 12);
                            break;
                        }
                    }
                }
            }
        } else {
            int stopped = 1;
            for (i = 0; i < SLOT_REEL_COUNT; i++) {
                if (mReelScroll[i] != 0) {
                    stopped = 0;
                }
            }
            if (stopped == 1) {
                mHasMatch = SlotReels_CheckStopped();
                mPayoutMultiplier = 0;
                if (mHasMatch != 0) {
                    mPayoutMultiplier += sSlot1Payouts[mMatchedSymbol];
                }
                if (mWildCount != 0 && mWildCount < SLOT_REEL_COUNT) {
                    mPayoutMultiplier += mWildCount << 1;
                }
                Mg_SaveRecordPair(mCredits + mPayoutMultiplier * BET_ICON(&mBetIcon)->mBetCount,
                                  mHudScore);
                mState = SLOT1_JUDGE;
                mStateTimer = SLOT_ONE_SECOND;
            }
        }
        break;
    }
    case SLOT1_JUDGE:
        if (DecIfAbove0_Byte(&mStateTimer) == 0) {
            if (mHasMatch != 0) {
                mMatchBlink.Start(sSlotMatchBlinkX[mMatchedSymbol][0],
                                  sSlotMatchBlinkY[mMatchedSymbol][0]);
            }
            if (mWildCount != 0 && mWildCount < SLOT_REEL_COUNT) {
                mWildBlink.Start(sSlotWildBlinkPos[mWildCount - 1][0],
                                 sSlotWildBlinkPos[mWildCount - 1][1]);
            }
            if (mPayoutMultiplier != 0) {
                mState = SLOT1_PAYOUT_DELAY;
                mStateTimer = SLOT1_PAYOUT_DELAY_FRAMES;
                mPayoutLamp.Start();
                Sound_PlayBank2_2D(NCS_SE_SYS_CORRECT_CHIME);
            } else {
                mState = SLOT1_NO_WIN;
                mStateTimer = SLOT_ONE_SECOND;
                Sound_PlayBank2_2D(NCS_SE_SYS_BUZZER);
            }
            mPromptEnabled = 0;
        }
        break;
    case SLOT1_PAYOUT_DELAY:
        if (DecIfAbove0_Byte(&mStateTimer) == 0) {
            mBetIcon.ArmPayout(mPayoutMultiplier);
            mStateTimer = SLOT_ONE_SECOND;
            mState = SLOT1_PAYOUT;
        }
        break;
    case SLOT1_PAYOUT: {
        int done = BET_ICON(&mBetIcon)->mPayoutTicks == 0;
        if (done != 0) {
            Mg_SubmitScore(mCredits);
            if (DecIfAbove0_Byte(&mStateTimer) == 0) {
                StartRound(MG_STATE_WIN);
            }
        }
        break;
    }
    case SLOT1_NO_WIN:
        if (DecIfAbove0_Byte(&mStateTimer) == 0) {
            if (mCredits > 0) {
                StartRound(MG_STATE_LOSE);
            } else {
                int j;
                for (j = 0; j < SLOT_REEL_COUNT; j++) {
                    mReelScroll[j] += FX32_CONST(SLOT1_REEL_SCROLL_UNIT);
                    mSymbolIndex[j]++;
                    mSymbolIndex[j] %= SLOT1_STRIP_LENGTH;
                    mReelStrip[j][mSymbolIndex[j]] = SLOT1_SYMBOL_OVER;
                }
                mState = SLOT1_OVER_REEL0;
            }
        }
        break;
    case SLOT1_OVER_REEL0:
    case SLOT1_OVER_REEL1: {
        int idx = (mState - SLOT1_OVER_REEL0) >> 1;
        mReelScroll[idx] -= DEG(45);
        if ((int)mReelScroll[idx] < 0) {
            mReelScroll[idx] = 0;
            mStateTimer = SLOT1_OVER_PAUSE_FRAMES;
            mState++;
            PlayBank2AtScreenX(NCS_SE_MGM_SLOT_OVER, sSlot1ReelPos[idx][0] << 12);
            if (idx == 0) {
                Mg_PlayJingle((void *)NCS_BGM_OVERSLOT);
            }
        }
        break;
    }
    case SLOT1_OVER_REEL2:
        mReelScroll[2] -= DEG(45);
        if ((int)mReelScroll[2] < 0) {
            mReelScroll[2] = 0;
            mStateTimer = SLOT_ONE_SECOND;
            mState = SLOT1_GAME_OVER;
            PlayBank2AtScreenX(NCS_SE_MGM_SLOT_OVER, sSlot1ReelPos[2][0] << 12);
        }
        break;
    case SLOT1_GAME_OVER:
        if (DecIfAbove0_Byte(&mStateTimer) == 0) {
            dScene_c::SetFaders(&gSceneWipe);
            gSceneWipe.SetType(SLOT1_SCENE_WIPE_TYPE);
            dScene_c::StartSceneFade(SLOT1_SCENE_FADE_SCENE, 0, 0);
        }
        break;
    case SLOT1_OVER_PAUSE0:
    case SLOT1_OVER_PAUSE1:
        if (DecIfAbove0_Byte(&mStateTimer) == 0) {
            mState++;
        }
        break;
    }
    mBetIcon.Behavior();
    mMatchBlink.Tick();
    mWildBlink.Tick();
    mPayoutLamp.Tick();
    return 1;
}

s32 dScMgSlot1_c::InitResources() {
    volatile unsigned short fill;
    int i, j;

    G2_SetBG2Priority(SLOT1_BG2_PRIORITY);
    G2_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9000,
                         GX_BG_CHARBASE_0x10000);
    G2_BG2Mosaic(0);
    G2_SetBG3Priority(SLOT_BG3_PRIORITY);
    G2_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9800,
                         GX_BG_CHARBASE_0x10000);
    G2_BG3Mosaic(0);

    LoadCompressedFileAt(ASSET_D_2D_MG_BG_SLOT_UP_NCG_BIN, (void *)G2_GetBG3CharPtr());
    LoadCompressedFileAt(ASSET_D_2D_MG_BG_SLOT_GRADE_NCG_BIN, (char *)G2_GetBG2CharPtr() + SLOT1_GRADE_CHAR_OFFSET);
    {
        void *h = LoadFile(ASSET_D_2D_MG_BG_SLOT_UP_NCL_BIN);
        GX_LoadBGPltt(h, SLOT_BG_PLTT_OFFSET, SLOT_BG_PLTT_BYTES);
        Deallocate(h);
    }
    LoadCompressedFileAt(ASSET_D_2D_MG_BG_SLOT_SCORE_UP_NSC_BIN, G2_GetBG2ScrPtr());
    LoadCompressedFileAt(ASSET_D_2D_MG_BG_SLOT_UP_NSC_BIN, G2_GetBG3ScrPtr());

    gMainScreenLayers = DISPLAY_LAYER_BG2 | DISPLAY_LAYER_BG3 | DISPLAY_LAYER_OBJ;

    G2S_SetBG0Priority(1);
    G2S_SetBG0Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xa000,
                      GX_BG_CHARBASE_0x10000, GX_BG_EXTPLTT_01);
    G2S_BG0Mosaic(0);
    G2S_SetBG1Priority(1);
    G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_512x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0000,
                      GX_BG_CHARBASE_0x10000, GX_BG_EXTPLTT_01);
    G2S_BG0Mosaic(0);
    SetSubBg1Offset(SLOT_SUB_BG1_SCROLL_X, 0);

    G2S_SetBG2Priority(SLOT1_BG2_PRIORITY);
    G2S_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9000,
                          GX_BG_CHARBASE_0x18000);
    G2S_BG2Mosaic(0);
    G2S_SetBG3Priority(SLOT_BG3_PRIORITY);
    G2S_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9800,
                          GX_BG_CHARBASE_0x10000);
    G2S_BG3Mosaic(0);

    LoadCompressedFileAt(ASSET_D_2D_MG_BG_SLOT_DOWN_NCG_BIN, G2S_GetBG2CharPtr());
    LoadCompressedFileAt(ASSET_D_2D_MG_BG_SLOT_GRADE_NCG_BIN, (char *)G2S_GetBG0CharPtr() + SLOT1_GRADE_CHAR_OFFSET);
    {
        void *h = LoadFile(ASSET_D_2D_MG_BG_SLOT_DOWN_NCL_BIN);
        GXS_LoadBGPltt(h, SLOT_BG_PLTT_OFFSET, SLOT_BG_PLTT_BYTES);
        Deallocate(h);
    }
    LoadCompressedFileAt(ASSET_D_2D_GRADE_NSC_BIN, G2S_GetBG0ScrPtr());
    LoadCompressedFileAt(ASSET_D_2D_BADWIZER_NSC_BIN, (char *)G2S_GetBG1ScrPtr() + SLOT_SCREEN_BYTES);
    LoadCompressedFileAt(ASSET_D_2D_MG_BG_SLOT_DOWN_NSC_BIN, G2S_GetBG2ScrPtr());

    {
        char *d3 = (char *)G2S_GetBG3ScrPtr();
        fill = SLOT1_BG1_FILL;
        MI_CpuFill16(d3, fill, SLOT_SCREEN_BYTES);
    }

    LoadCompressedFileAt(sSlotNcgByLanguage[GetGameLanguage()], G2_GetOBJCharPtr());
    LoadCompressedFileAt(sSlotNcgByLanguage[GetGameLanguage()], G2S_GetOBJCharPtr());

    {
        void *h = LoadFile(ASSET_D_2D_MG_SLOT_NCL_BIN);
        GX_LoadOBJPltt(h, 0, SLOT1_OBJ_PLTT_BYTES);
        GXS_LoadOBJPltt(h, 0, SLOT1_OBJ_PLTT_BYTES);
        Deallocate(h);
    }

    gSubScreenLayers =
        DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2 | DISPLAY_LAYER_BG3 | DISPLAY_LAYER_OBJ;
    G2_BlendNone();
    G2S_SetBlendAlpha(1, SLOT1_BLEND_PLANE2, SLOT1_BLEND_EV1, SLOT1_BLEND_EV2);

    sMgWinBannerX = SLOT_BANNER_X;
    sMgWinBannerY = SLOT1_BANNER_Y;
    sMgLoseBannerX = SLOT_BANNER_X;
    sMgLoseBannerY = SLOT1_BANNER_Y;
    sMgMainBannerX = SLOT_BANNER_X;
    sMgMainBannerY = SLOT1_BANNER_Y;

    if (param1 & SLOT1_ALT_REELS_MASK) {
        unsigned char *tbl = sSlotReelSymbolsAlt;
        for (j = 0; j < SLOT_REEL_COUNT; j++) {
            for (i = 0; i < SLOT1_STRIP_LENGTH; i++) {
                mReelStrip[j][i] = tbl[i];
            }
            mSymbolIndex[j] = 0;
            mReelScroll[j] = FX32_CONST(SLOT1_REEL_SCROLL_UNIT);
            mReelSpinning[j] = 1;
            tbl += SLOT1_STRIP_LENGTH;
        }
    } else {
        int k;
        unsigned char *tbl = sSlotReelSymbols;
        for (k = 0; k < SLOT_REEL_COUNT; k++) {
            for (i = 0; i < SLOT1_STRIP_LENGTH; i++) {
                mReelStrip[k][i] = tbl[i];
            }
            mSymbolIndex[k] = 0;
            mReelScroll[k] = FX32_CONST(SLOT1_REEL_SCROLL_UNIT);
            mReelSpinning[k] = 1;
            tbl += SLOT1_STRIP_LENGTH;
        }
    }

    mMatchedSymbol = SLOT_SYMBOL_WILD;
    mStartCredits = SLOT1_START_CREDITS;
    Mg_SubmitScore(mStartCredits);
    mBetIcon.Place();
    StartRound(MG_STATE_RETRY_PROMPT);
    Mg_SetTopScreenYOffset(SLOT_TOP_SCREEN_Y_OFFSET);
    gFrameStep = 1;
    return 1;
}

inline dScMgSlot1_c::dScMgSlot1_c() {
    mMatchBlink.Clear();
    mWildBlink.Clear();
    mPayoutLamp.Clear();
}

void *dScMgSlot1_c_classInit(void) {
    return new dScMgSlot1_c;
}

BaseSpawnInfo<void> g_profile_MG_SLOT1 = {dScMgSlot1_c_classInit, 364, 364};

SlotState sSlot3StateTable[8] = {
    &dScMgSlot3_c::StateIntro,    &dScMgSlot3_c::StateSpin,   &dScMgSlot3_c::StateJudge,
    &dScMgSlot3_c::StatePayout,   &dScMgSlot3_c::StatePayout, &dScMgSlot3_c::StateWait,
    &dScMgSlot3_c::StateGameOver, &dScMgSlot3_c::StateDone,
};

int sSmartballCellOrder[41];
