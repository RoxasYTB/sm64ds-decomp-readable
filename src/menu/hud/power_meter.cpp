enum dMeter_c_AssetId {
    ASSET_D_2D_BTM_ICON_NCG_BIN = 0x0229,
    ASSET_D_2D_BTM_ICON_NCL_BIN = 0x022a,
    ASSET_D_2D_CMN_ICON_E_NCG_BIN = 0x0269,
    ASSET_D_2D_CMN_ICON_F_NCG_BIN = 0x026a,
    ASSET_D_2D_CMN_ICON_G_NCG_BIN = 0x026c,
    ASSET_D_2D_CMN_ICON_I_NCG_BIN = 0x026e,
    ASSET_D_2D_CMN_ICON_S_NCG_BIN = 0x0270,
    ASSET_D_2D_UPR_ICON_P_NCL_BIN = 0x980f
};

#define HEALTH_METER_IDLE          0
#define HEALTH_METER_SHOW          1
#define HEALTH_METER_WAIT_COUNTERS 2
#define HEALTH_METER_SPEND_LIFE    3
#define HEALTH_METER_HIDE          4
#define HEALTH_METER_HIDE_FOR_STAR 5
#define HEALTH_METER_STAR_HIDDEN   6

#define METER_FULL_HEALTH 8

#define METER_DIGIT_WIDTH      9
#define METER_NUM_DIGITS       3
#define METER_TWO_DIGITS_MAX   99
#define METER_ONE_DIGIT_MAX    9
#define METER_DIGIT_Y          2
#define METER_ICON_Y           10
#define METER_ICON_WIDTH       16
#define METER_LIFE_DIGITS_X    0x18
#define METER_ICON_ROW_X       0x10
#define METER_RED_COIN_STEP    0xb
#define METER_RED_COIN_Y_LOWERED 0x1c
#define METER_SILVER_STAR_STEP 0x11
#define METER_LIFE_X           0x10
#define METER_LIFE_HIDDEN_X    (-0x3A)
#define METER_LIFE_OUT_X       (-0x38)
#define METER_STAR_X           0xF0
#define METER_STAR_OFFSCREEN_X 0x120
#define METER_SLIDE_STEP       4
#define METER_COUNTER_FLAG_LIFE 1
#define METER_COUNTER_FLAG_STAR 2
#define METER_HEALTH_X         0x80
#define METER_HEALTH_Y_RESTING 0x19
#define METER_HEALTH_Y_HIDDEN  (-0x18)
#define METER_HEALTH_Y_HIT     0x39
#define METER_HEALTH_TICK_FRAMES        30
#define METER_HEALTH_RECOVER_TICK_FRAMES 16
#define METER_HEALTH_HIT_HOLD_FRAMES    90
#define METER_HEALTH_HOLD_FRAMES        60
#define METER_VS_TIMER_START   30
#define METER_VS_TICK_FRAMES   180
#define METER_VS_TIME_UP_FRAMES 60
#define METER_VS_LAST_UNITS    3
#define METER_VS_WARNING_UNITS 5
#define METER_VS_WARNING_PALETTE 0xb
#define METER_VS_TIMER_Y_START 10
#define METER_VS_TIMER_Y_SLIDE_END 0x30
#define METER_VS_TIMER_Y_FINAL 0x38
#define METER_VS_CAPTION_X     0x84
#define METER_VS_CAPTION_Y     9
#define METER_VS_TENS_X        0x74
#define METER_VS_ONES_X        0x84
#define METER_VS_SINGLE_DIGIT_X 0x7c
#define METER_VS_TIME_UP_X     0x80

#define METER_ICON_BANK_OFFSET 0x2000
#define METER_CMN_PLTT_SIZE    0x120
#define METER_SCREEN_PLTT_SIZE 0xE0
#define METER_LEVEL_CLEAR_STEP_MENU 3

#define METER_CAM_L_LEFT_X     0x19
#define METER_CAM_L_RIGHT_X    0xbf
#define METER_CAM_R_LEFT_X     0x41
#define METER_CAM_R_RIGHT_X    0xe7
#define METER_CAM_ROW_Y        0xa5
#define METER_CAM_S_ROW_Y      0xad
#define METER_CAM_ZOOM_ROW_Y_DUAL 0x85
#define METER_CLOCK_TICKS_PER_MS 33514
#define METER_CLOCK_TICKS_PER_SECOND 33514000

#include "menu/hud/power_meter.h"
#include "game/stage/area_ids.h"
#include "engine/render/sprite_oam.h"
#include "nitro/gx/gx_vram_load.h"
#include "game/stage/course_timer.h"
#include "game/game_decls.h"
#include "engine/display/fader_brightness.h"
#include "base_types.h"
#include "game/player/player_decls.h"
#include "game/player/player_actor.h"
#include "game/camera/camera.h"
#include "game/stage/stage_scene.h"
#include "game/player/player_controls.h"
#include "engine/save/save_file.h"
#include "engine/input/controller_state.h"
#include "audio/sound_player.h"
#include "game/actor/spawn_params.h"
#include "game/stage/stage_events.h"
#include "nitro/gx/gx_background_control.h"
#include "engine/link/wireless_session.h"
#include "audio/sound_ids.h"
#include "menu/message/language_ids.h"
#include "menu/hud/power_meter_ids.h"
#include "nitro/pad/pad_input.h"
#include "nitro/hw/io_registers.h"

#define ASSET_D_2D_BATTLE_BTM_ICON_NCG_BIN   0x8000
#define ASSET_D_2D_BATTLE_BTM_ICON_NCL_BIN   0x8001
#define ASSET_D_2D_BATTLE_CMN_ICON_NCL_BIN   0x8002
#define ASSET_D_2D_BATTLE_UPR_ICON_NCL_BIN   0x8003
#define ASSET_D_2D_BATTLE_CMN_ICON_E_NCG_BIN 0xa003
#define ASSET_D_2D_BATTLE_UPR_ICON_E_NCG_BIN 0xa007
#define ASSET_D_2D_CMN_ICON_E_NCL_BIN        0xa00a
#define ASSET_D_2D_UPR_ICON_E_NCG_BIN        0xa00e
#define ASSET_D_2D_BATTLE_CMN_ICON_F_NCG_BIN 0xa403
#define ASSET_D_2D_BATTLE_UPR_ICON_F_NCG_BIN 0xa407
#define ASSET_D_2D_CMN_ICON_F_NCL_BIN        0xa40a
#define ASSET_D_2D_UPR_ICON_F_NCG_BIN        0xa40e
#define ASSET_D_2D_BATTLE_CMN_ICON_G_NCG_BIN 0xa803
#define ASSET_D_2D_BATTLE_UPR_ICON_G_NCG_BIN 0xa807
#define ASSET_D_2D_CMN_ICON_G_NCL_BIN        0xa80a
#define ASSET_D_2D_UPR_ICON_G_NCG_BIN        0xa80e
#define ASSET_D_2D_BATTLE_CMN_ICON_I_NCG_BIN 0xac03
#define ASSET_D_2D_BATTLE_UPR_ICON_I_NCG_BIN 0xac07
#define ASSET_D_2D_CMN_ICON_I_NCL_BIN        0xac0a
#define ASSET_D_2D_UPR_ICON_I_NCG_BIN        0xac0e
#define ASSET_D_2D_BATTLE_CMN_ICON_S_NCG_BIN 0xb003
#define ASSET_D_2D_BATTLE_UPR_ICON_S_NCG_BIN 0xb007
#define ASSET_D_2D_CMN_ICON_S_NCL_BIN        0xb00a
#define ASSET_D_2D_UPR_ICON_S_NCG_BIN        0xb00e

struct OamAttr;
struct Matrix2x2;

extern "C" {
extern unsigned char gShowRaceTimer;
extern Timer gRaceTimer;
extern unsigned char gLocalPlayerId;
extern unsigned char gMeterCounterSlideState;
extern signed char gNumLives;
struct OamAttr;
extern daPly_c *gPlayers[];
extern u8 gZoomButtonActiveTimer;
extern dCamera_c *gCamera;
extern ControllerInput gControllerInputs[];
extern int gFrameStep;
extern u32 gNextActorUpdateMask;
extern u8 gMsgBoxOpen;
extern signed char gNumStageStars[];
extern unsigned char gGameMode;
extern unsigned char gPrevReturnState;
extern unsigned char gNewStarCollected;
extern unsigned char gLevelClearStep;
extern int gGlobalTimer;
extern signed char gNumRedCoins[];
extern signed char gCurrentSublevel;
extern int SublevelToLevel(int i);
extern unsigned char gGamePaused;
extern unsigned char gLevelClearScreenActive;
extern unsigned char gVsExitScreenActive;
extern unsigned char gGameOverScreenActive;
extern int GetOwnerLanguage(void);

extern unsigned char gVsCountdownNumber;
extern unsigned short gVsTimerTickTimer;
extern unsigned char gSubScreenLayers;
extern unsigned char gMeterShownHealth;
extern unsigned char gShowTouchScreenArrows;
extern dFdBrightness_c *gSceneFader;
void *LoadFile(int handle);
void DecompressLZ16(void *src, void *dst);
void Deallocate(void *handle);
}
extern unsigned char NumStars(void);

static inline int IsVsMode(void) {
    return gGameMode == 1;
}

static inline int StarCountVisible(void) {
    if (gNewStarCollected != 0) {
        if (gLevelClearStep == METER_LEVEL_CLEAR_STEP_MENU && (gGlobalTimer & 0x18) == 0)
            return 0;
        return 1;
    }
    return 1;
}

dMeter_c *dMeter_c_classInit() {
    return new dMeter_c();
}

extern "C" BaseSpawnInfo<dMeter_c> g_profile_METER = {
    dMeter_c_classInit, 0x014e,
    0x014e,
};

extern "C" volatile unsigned short gMeterDecimalDivisors[4] = {100, 10, 1, 0};

OamAttr *OAM::HEALTH_METERS[9] = {
    &OAM::HEALTH_METER_0, &OAM::HEALTH_METER_1, &OAM::HEALTH_METER_2,
    &OAM::HEALTH_METER_3, &OAM::HEALTH_METER_4, &OAM::HEALTH_METER_5,
    &OAM::HEALTH_METER_6, &OAM::HEALTH_METER_7, &OAM::HEALTH_METER_8,
};

extern "C" {
extern OamAttr gHealthMeterEs0;
extern OamAttr gHealthMeterEs1;
extern OamAttr gHealthMeterEs2;
extern OamAttr gHealthMeterEs3;
extern OamAttr gHealthMeterEs4;
extern OamAttr gHealthMeterEs5;
extern OamAttr gHealthMeterEs6;
extern OamAttr gHealthMeterEs7;
extern OamAttr gHealthMeterEs8;
extern OamAttr gHealthMeterFrIt0;
extern OamAttr gHealthMeterFrIt1;
extern OamAttr gHealthMeterFrIt2;
extern OamAttr gHealthMeterFrIt3;
extern OamAttr gHealthMeterFrIt4;
extern OamAttr gHealthMeterFrIt5;
extern OamAttr gHealthMeterFrIt6;
extern OamAttr gHealthMeterFrIt7;
extern OamAttr gHealthMeterFrIt8;
}

OamAttr *OAM::HEALTH_METERS_ES[9] = {
    &gHealthMeterEs0, &gHealthMeterEs1, &gHealthMeterEs2,
    &gHealthMeterEs3, &gHealthMeterEs4, &gHealthMeterEs5,
    &gHealthMeterEs6, &gHealthMeterEs7, &gHealthMeterEs8,
};

OamAttr *OAM::HEALTH_METERS_FR_IT[9] = {
    &gHealthMeterFrIt0, &gHealthMeterFrIt1, &gHealthMeterFrIt2,
    &gHealthMeterFrIt3, &gHealthMeterFrIt4, &gHealthMeterFrIt5,
    &gHealthMeterFrIt6, &gHealthMeterFrIt7, &gHealthMeterFrIt8,
};

extern "C" int gHealthMeterPaletteOffsets[9] = {
    0x30, 0x30, 0x30, 0x20, 0x20, 0x10, 0x10, 0, 0,
};

extern "C" short gHealthMeterPalettes[64] = {
    0x2ebf, 0x29f1, 0x2884, 0x3cc3, 0x60c1, 0x6ce1, 0x5942, 0x7d01, 0x6d61, 0x7d61, 0x79a1,
    0x7e01, 0x7e61, 0x7ec1, 0x7fe5, 0x7fec, 0x2ebf, 0x29aa, 0x04e1, 0x0501, 0x0541, 0x09a2,
    0x0e23, 0x0681, 0x0aa4, 0x06e1, 0x0b22, 0x0761, 0x07a1, 0x07c1, 0x07e1, 0x1b87, 0x2ebf,
    0x1d6d, 0x0464, 0x0485, 0x04a6, 0x04c7, 0x04e9, 0x052a, 0x096d, 0x0dd1, 0x0eb6, 0x0b39,
    0x0b9c, 0x07bd, 0x07de, 0x07ff, 0x2ebf, 0x256c, 0x0423, 0x0425, 0x0426, 0x0826, 0x0428,
    0x082a, 0x042d, 0x084d, 0x0432, 0x1095, 0x043b, 0x149b, 0x14bf, 0x18df,
};

int dMeter_c::InitResources() {
    if (IsVsMode()) {
        void *h;
        if (GetOwnerLanguage() == OWNER_LANGUAGE_SPANISH) {
            h = LoadFile(ASSET_D_2D_BATTLE_CMN_ICON_S_NCG_BIN);
            DecompressLZ16(h, G2_GetOBJCharPtr());
            DecompressLZ16(h, G2S_GetOBJCharPtr());
            Deallocate(h);
            h = LoadFile(ASSET_D_2D_BATTLE_UPR_ICON_S_NCG_BIN);
            DecompressLZ16(h, (u8 *)G2_GetOBJCharPtr() + METER_ICON_BANK_OFFSET);
            Deallocate(h);
        } else if (GetOwnerLanguage() == OWNER_LANGUAGE_ITALIAN) {
            h = LoadFile(ASSET_D_2D_BATTLE_CMN_ICON_I_NCG_BIN);
            DecompressLZ16(h, G2_GetOBJCharPtr());
            DecompressLZ16(h, G2S_GetOBJCharPtr());
            Deallocate(h);
            h = LoadFile(ASSET_D_2D_BATTLE_UPR_ICON_I_NCG_BIN);
            DecompressLZ16(h, (u8 *)G2_GetOBJCharPtr() + METER_ICON_BANK_OFFSET);
            Deallocate(h);
        } else if (GetOwnerLanguage() == OWNER_LANGUAGE_GERMAN) {
            h = LoadFile(ASSET_D_2D_BATTLE_CMN_ICON_G_NCG_BIN);
            DecompressLZ16(h, G2_GetOBJCharPtr());
            DecompressLZ16(h, G2S_GetOBJCharPtr());
            Deallocate(h);
            h = LoadFile(ASSET_D_2D_BATTLE_UPR_ICON_G_NCG_BIN);
            DecompressLZ16(h, (u8 *)G2_GetOBJCharPtr() + METER_ICON_BANK_OFFSET);
            Deallocate(h);
        } else if (GetOwnerLanguage() == OWNER_LANGUAGE_FRENCH) {
            h = LoadFile(ASSET_D_2D_BATTLE_CMN_ICON_F_NCG_BIN);
            DecompressLZ16(h, G2_GetOBJCharPtr());
            DecompressLZ16(h, G2S_GetOBJCharPtr());
            Deallocate(h);
            h = LoadFile(ASSET_D_2D_BATTLE_UPR_ICON_F_NCG_BIN);
            DecompressLZ16(h, (u8 *)G2_GetOBJCharPtr() + METER_ICON_BANK_OFFSET);
            Deallocate(h);
        } else {
            h = LoadFile(ASSET_D_2D_BATTLE_CMN_ICON_E_NCG_BIN);
            DecompressLZ16(h, G2_GetOBJCharPtr());
            DecompressLZ16(h, G2S_GetOBJCharPtr());
            Deallocate(h);
            h = LoadFile(ASSET_D_2D_BATTLE_UPR_ICON_E_NCG_BIN);
            DecompressLZ16(h, (u8 *)G2_GetOBJCharPtr() + METER_ICON_BANK_OFFSET);
            Deallocate(h);
        }
        h = LoadFile(ASSET_D_2D_BATTLE_BTM_ICON_NCG_BIN);
        DecompressLZ16(h, (u8 *)G2S_GetOBJCharPtr() + METER_ICON_BANK_OFFSET);
        Deallocate(h);
        h = LoadFile(ASSET_D_2D_BATTLE_CMN_ICON_NCL_BIN);
        GX_LoadOBJPltt(h, 0, METER_CMN_PLTT_SIZE);
        GXS_LoadOBJPltt(h, 0, METER_CMN_PLTT_SIZE);
        Deallocate(h);
        h = LoadFile(ASSET_D_2D_BATTLE_UPR_ICON_NCL_BIN);
        GX_LoadOBJPltt(h, METER_CMN_PLTT_SIZE, METER_SCREEN_PLTT_SIZE);
        Deallocate(h);
        h = LoadFile(ASSET_D_2D_BATTLE_BTM_ICON_NCL_BIN);
        GXS_LoadOBJPltt(h, METER_CMN_PLTT_SIZE, METER_SCREEN_PLTT_SIZE);
        Deallocate(h);
    } else {
        void *h;
        if (GetOwnerLanguage() == OWNER_LANGUAGE_SPANISH)
            h = LoadFile(ASSET_D_2D_CMN_ICON_S_NCG_BIN);
        else if (GetOwnerLanguage() == OWNER_LANGUAGE_ITALIAN)
            h = LoadFile(ASSET_D_2D_CMN_ICON_I_NCG_BIN);
        else if (GetOwnerLanguage() == OWNER_LANGUAGE_GERMAN)
            h = LoadFile(ASSET_D_2D_CMN_ICON_G_NCG_BIN);
        else if (GetOwnerLanguage() == OWNER_LANGUAGE_FRENCH)
            h = LoadFile(ASSET_D_2D_CMN_ICON_F_NCG_BIN);
        else
            h = LoadFile(ASSET_D_2D_CMN_ICON_E_NCG_BIN);
        DecompressLZ16(h, G2_GetOBJCharPtr());
        DecompressLZ16(h, G2S_GetOBJCharPtr());
        Deallocate(h);
        if (GetOwnerLanguage() == OWNER_LANGUAGE_SPANISH)
            h = LoadFile(ASSET_D_2D_UPR_ICON_S_NCG_BIN);
        else if (GetOwnerLanguage() == OWNER_LANGUAGE_ITALIAN)
            h = LoadFile(ASSET_D_2D_UPR_ICON_I_NCG_BIN);
        else if (GetOwnerLanguage() == OWNER_LANGUAGE_GERMAN)
            h = LoadFile(ASSET_D_2D_UPR_ICON_G_NCG_BIN);
        else if (GetOwnerLanguage() == OWNER_LANGUAGE_FRENCH)
            h = LoadFile(ASSET_D_2D_UPR_ICON_F_NCG_BIN);
        else
            h = LoadFile(ASSET_D_2D_UPR_ICON_E_NCG_BIN);
        DecompressLZ16(h, (u8 *)G2_GetOBJCharPtr() + METER_ICON_BANK_OFFSET);
        Deallocate(h);
        h = LoadFile(ASSET_D_2D_BTM_ICON_NCG_BIN);
        DecompressLZ16(h, (u8 *)G2S_GetOBJCharPtr() + METER_ICON_BANK_OFFSET);
        Deallocate(h);
        if (GetOwnerLanguage() == OWNER_LANGUAGE_SPANISH)
            h = LoadFile(ASSET_D_2D_CMN_ICON_S_NCL_BIN);
        else if (GetOwnerLanguage() == OWNER_LANGUAGE_ITALIAN)
            h = LoadFile(ASSET_D_2D_CMN_ICON_I_NCL_BIN);
        else if (GetOwnerLanguage() == OWNER_LANGUAGE_GERMAN)
            h = LoadFile(ASSET_D_2D_CMN_ICON_G_NCL_BIN);
        else if (GetOwnerLanguage() == OWNER_LANGUAGE_FRENCH)
            h = LoadFile(ASSET_D_2D_CMN_ICON_F_NCL_BIN);
        else
            h = LoadFile(ASSET_D_2D_CMN_ICON_E_NCL_BIN);
        GX_LoadOBJPltt(h, 0, METER_CMN_PLTT_SIZE);
        GXS_LoadOBJPltt(h, 0, METER_CMN_PLTT_SIZE);
        Deallocate(h);
        h = LoadFile(ASSET_D_2D_UPR_ICON_P_NCL_BIN);
        GX_LoadOBJPltt(h, METER_CMN_PLTT_SIZE, METER_SCREEN_PLTT_SIZE);
        Deallocate(h);
        h = LoadFile(ASSET_D_2D_BTM_ICON_NCL_BIN);
        GXS_LoadOBJPltt(h, METER_CMN_PLTT_SIZE, METER_SCREEN_PLTT_SIZE);
        Deallocate(h);
    }

    mUnusedVsCount = 0;
    mUnusedVsTickTimer = METER_VS_TICK_FRAMES;
    mVsTimerY = METER_VS_TIMER_Y_START;
    if (IsVsMode()) {
        if (gCurrentSublevel == SUBLEVEL_VS_MAIN)
            mVsTimer = METER_VS_TIMER_START;
        else if (gCurrentSublevel == SUBLEVEL_VS_ISLAND)

            *(u16 *)&mVsTimer = METER_VS_TIMER_START;
        else
            mVsTimer = METER_VS_TIMER_START;
    } else {
        mVsTimer = METER_VS_TIMER_START;
    }

    gVsTimerTickTimer = METER_VS_TICK_FRAMES;
    gShowRaceTimer = 0;
    gMeterShownHealth = gPlayers[gLocalPlayerId]->GetHealth();
    if (gMeterShownHealth == METER_FULL_HEALTH) {
        mHealthMeterY = METER_HEALTH_Y_HIDDEN;
        mUnusedHealthFlag = 0;
        mHealthMeterState = HEALTH_METER_IDLE;
    } else {
        mHealthMeterY = 0x18;
        mHealthMeterState = HEALTH_METER_SHOW;
    }

    int starDigitsWidth = 0;
    if (!IsVsMode()) {
        int n = NumStars();
        if (n > METER_TWO_DIGITS_MAX)
            starDigitsWidth = METER_DIGIT_WIDTH * METER_NUM_DIGITS;
        else if (n > METER_ONE_DIGIT_MAX)
            starDigitsWidth = METER_DIGIT_WIDTH * 2;
        else
            starDigitsWidth = METER_DIGIT_WIDTH;
    }

    if (IsVsMode()) {
        gMeterCounterSlideState = COUNTER_SLIDE_IDLE;
        mLifeCountX = METER_LIFE_X;
        mStarCountX = METER_STAR_X;
        mStarCountSlideIn = 0;
    } else if (!(gSaveBlock.file.flags2 & FILE_FLAGS2_INTRO_DONE)) {
        gMeterCounterSlideState = COUNTER_SLIDE_RETURN;
        mLifeCountX = METER_LIFE_HIDDEN_X;
        mStarCountX = (s16)(starDigitsWidth + METER_STAR_OFFSCREEN_X);
        mStarCountSlideIn = 1;
    } else if (gPrevReturnState == LEVEL_RETURN_DEATH) {
        gMeterCounterSlideState = COUNTER_SLIDE_HIDDEN;
        mLifeCountX = METER_LIFE_HIDDEN_X;
        mStarCountX = METER_STAR_X;
        mStarCountSlideIn = 0;
    } else if (gPrevReturnState == LEVEL_RETURN_EXIT) {
        gMeterCounterSlideState = COUNTER_SLIDE_START_IN;
        mLifeCountX = METER_LIFE_HIDDEN_X;
        mStarCountX = (s16)(starDigitsWidth + METER_STAR_OFFSCREEN_X);
        mStarCountSlideIn = 0;
    } else {
        gMeterCounterSlideState = COUNTER_SLIDE_IDLE;
        mLifeCountX = METER_LIFE_X;
        mStarCountX = METER_STAR_X;
        mStarCountSlideIn = 0;
    }

    ClearLinkErrors();
    return 1;
}

int dMeter_c::Behavior() {
    int vs;

    if (gSceneFader->IsAtStart() == 0 ||
        ((vs = IsVsMode()) == 0 && (gSaveBlock.file.flags2 & FILE_FLAGS2_INTRO_DONE) == 0))
        return 1;
    if (vs != 0) {
        UpdateVsTimer();
    } else {
        int flags;
        int n;

        UpdateHealthMeter();
        n = NumStars();
        flags = 0;
        if (n > METER_TWO_DIGITS_MAX)
            n = METER_DIGIT_WIDTH * METER_NUM_DIGITS;
        else if (n > METER_ONE_DIGIT_MAX)
            n = METER_DIGIT_WIDTH * 2;
        else
            n = METER_DIGIT_WIDTH;

        switch (gMeterCounterSlideState) {
        case COUNTER_SLIDE_START_IN:
            gMeterCounterSlideState = COUNTER_SLIDE_IN;
            break;
        case COUNTER_SLIDE_IN:
            if (mLifeCountX >= METER_LIFE_X) {
                mLifeCountX = METER_LIFE_X;
                flags = METER_COUNTER_FLAG_LIFE;
            } else {
                mLifeCountX += METER_SLIDE_STEP;
            }
            if (gPrevReturnState == LEVEL_RETURN_EXIT) {
                if (mStarCountX <= METER_STAR_X) {
                    mStarCountX = METER_STAR_X;
                    flags |= METER_COUNTER_FLAG_STAR;
                } else {
                    mStarCountX -= METER_SLIDE_STEP;
                }
            } else {
                flags |= METER_COUNTER_FLAG_STAR;
            }
            if (flags == (METER_COUNTER_FLAG_LIFE | METER_COUNTER_FLAG_STAR))
                gMeterCounterSlideState = COUNTER_SLIDE_SHOWN;
            break;
        case COUNTER_SLIDE_OUT:
            if (mHealthMeterHoldTimer == 0) {
                if (mLifeCountX < METER_LIFE_OUT_X) {
                    flags = METER_COUNTER_FLAG_LIFE;
                } else {
                    mLifeCountX -= METER_SLIDE_STEP;
                }
                if (gPrevReturnState == LEVEL_RETURN_EXIT) {
                    if (mStarCountX <= n + METER_STAR_OFFSCREEN_X) {
                        mStarCountX += METER_SLIDE_STEP;
                    } else {
                        flags |= METER_COUNTER_FLAG_STAR;
                    }
                } else {
                    flags |= METER_COUNTER_FLAG_STAR;
                }
                if (flags == (METER_COUNTER_FLAG_LIFE | METER_COUNTER_FLAG_STAR))
                    gMeterCounterSlideState = COUNTER_SLIDE_RETURN;
            }
            break;
        case COUNTER_SLIDE_RETURN:
            if (mLifeCountX >= METER_LIFE_X) {
                mLifeCountX = METER_LIFE_X;
                flags = METER_COUNTER_FLAG_LIFE;
            } else {
                mLifeCountX += METER_SLIDE_STEP;
            }
            if (gPrevReturnState == LEVEL_RETURN_EXIT || mStarCountSlideIn != 0) {
                if (mStarCountX <= METER_STAR_X) {
                    mStarCountX = METER_STAR_X;
                    flags |= METER_COUNTER_FLAG_STAR;
                } else {
                    mStarCountX -= METER_SLIDE_STEP;
                }
            } else {
                flags |= METER_COUNTER_FLAG_STAR;
            }
            if (flags == (METER_COUNTER_FLAG_LIFE | METER_COUNTER_FLAG_STAR)) {
                gMeterCounterSlideState = COUNTER_SLIDE_IDLE;
                mStarCountSlideIn = 0;
            }
            break;
        }
    }
    return 1;
}

int dMeter_c::Render() {
    if (IsVsMode()) {
        if (gVsMsgBoxOpen == 0) {
            if ((unsigned char)(gGamePaused | gLevelClearScreenActive | gVsExitScreenActive) == 0) {
                RenderVsTimer();
                RenderStarCount();
                RenderCoinCount();
                RenderCameraButtons();
            } else {
                if (gGameOverScreenActive != 0) {
                    RenderVsTimer();
                }
            }
        }
    } else if ((gSaveBlock.file.flags2 & FILE_FLAGS2_INTRO_DONE) != 0) {
        unsigned char v = gLevelClearScreenActive;
        if ((unsigned char)(gGamePaused | v | gVsExitScreenActive) == 0) {
            RenderHealthMeter();
            if (Event::GetBit(EVENT_COLLECTING_STAR) == 0) {
                RenderCoinCount();
                RenderRedCoins();
                RenderSilverStars();
                RenderTimeTimer();
            }
            if (gShowTouchScreenArrows != 0) {
                dScStage_c::RenderBouncingArrows();
            }
        } else {
            if (v != 0) {
                RenderLifeCount();
                RenderStarCount();
            }
        }
        unsigned char v2 = gLevelClearScreenActive;
        if ((unsigned char)(gGamePaused | v2 | gVsExitScreenActive) == 0 ||
            (v2 != 0 && gLevelClearStep < METER_LEVEL_CLEAR_STEP_MENU)) {
            RenderStarCount();
            RenderCameraButtons();
            RenderLifeCount();
        }
    }
    return 1;
}

void dMeter_c::OnPendingDestroy() {}

s32 dMeter_c::CleanupResources() {
    return 1;
}

void dMeter_c::UpdateHealthMeter() {
    int chr = gLocalPlayerId;
    daPly_c *player = gPlayers[chr];
    unsigned int health = (u8)(gPlayerHealth[chr] >> 8);
    if ((unsigned char)(gGamePaused | gLevelClearScreenActive | gVsExitScreenActive) != 0)
        return;
    if (mHealthMeterHoldTimer != 0)
        mHealthMeterHoldTimer -= gFrameStep;
    if (mHealthTickTimer != 0)
        mHealthTickTimer -= gFrameStep;
    if (Event::GetBit(EVENT_COLLECTING_STAR)) {
        unsigned char s = mHealthMeterState;
        if (s != 0) {
            if (s < HEALTH_METER_HIDE_FOR_STAR)
                mHealthMeterState = HEALTH_METER_HIDE_FOR_STAR;
        }
    }
    switch (mHealthMeterState) {
    case HEALTH_METER_IDLE:
        if (player->mIsUnderwater != 0) {
            mHealthMeterY = METER_HEALTH_Y_HIT;
            mHealthMeterState = HEALTH_METER_SHOW;
            return;
        }
        if (gMeterShownHealth <= health)
            return;
        mHealthMeterY = METER_HEALTH_Y_HIT;
        gMeterShownHealth--;
        mHealthTickTimer = METER_HEALTH_TICK_FRAMES;
        mHealthMeterHoldTimer = METER_HEALTH_HIT_HOLD_FRAMES;
        mHealthMeterState = HEALTH_METER_SHOW;
        return;
    case HEALTH_METER_SHOW:
        if (mHealthMeterHoldTimer == 0) {
            if (mHealthMeterY != METER_HEALTH_Y_RESTING) {
                mHealthMeterY -= METER_SLIDE_STEP;
                if (mHealthMeterY <= METER_HEALTH_Y_RESTING)
                    mHealthMeterY = METER_HEALTH_Y_RESTING;
            }
        }
        if (mHealthTickTimer != 0)
            return;
        {
            unsigned char cur = gMeterShownHealth;
            if (cur < health) {
                if ((int)(health - cur) > 1) {
                    gMeterShownHealth = cur + 1;
                    Sound_PlayBank2_2D(NCS_SE_SYS_RECOVER);
                    mHealthTickTimer = METER_HEALTH_RECOVER_TICK_FRAMES;
                    return;
                }
                gMeterShownHealth = health;
                Sound_PlayBank2_2D(NCS_SE_SYS_RECOVER);
                if (player->mIsUnderwater != 0)
                    return;
                if (health != METER_FULL_HEALTH)
                    return;
                if (gMeterCounterSlideState == COUNTER_SLIDE_HIDDEN) {
                    gMeterCounterSlideState = COUNTER_SLIDE_IN;
                    mHealthMeterState = HEALTH_METER_WAIT_COUNTERS;
                } else {
                    mHealthMeterHoldTimer = METER_HEALTH_HOLD_FRAMES;
                    mHealthMeterState = HEALTH_METER_HIDE;
                }
                return;
            }
            if (cur > health) {
                gMeterShownHealth = cur - 1;
                mHealthTickTimer = METER_HEALTH_TICK_FRAMES;
                return;
            }
            if (cur != METER_FULL_HEALTH)
                return;
            if (player->mIsUnderwater != 0)
                return;
            if (player->IsInAir())
                return;
            if (gMeterCounterSlideState == COUNTER_SLIDE_HIDDEN) {
                gMeterCounterSlideState = COUNTER_SLIDE_IN;
                mHealthMeterState = HEALTH_METER_WAIT_COUNTERS;
            } else {
                mHealthMeterHoldTimer = METER_HEALTH_HOLD_FRAMES;
                mHealthMeterState = HEALTH_METER_HIDE;
            }
        }
        return;
    case HEALTH_METER_WAIT_COUNTERS:
        if (gMeterCounterSlideState == COUNTER_SLIDE_SHOWN) {
            mHealthMeterHoldTimer = METER_HEALTH_HOLD_FRAMES;
            mHealthMeterState = HEALTH_METER_SPEND_LIFE;
        }
        return;
    case HEALTH_METER_SPEND_LIFE:
        if (mHealthMeterHoldTimer != 0)
            return;
        GiveLives(-1);
        Sound_PlayBank2_2D(NCS_SE_SYS_REST_DECLIMENT);
        gMeterCounterSlideState = COUNTER_SLIDE_OUT;
        mHealthMeterHoldTimer = METER_HEALTH_HOLD_FRAMES;
        mHealthMeterState = HEALTH_METER_HIDE;
        return;
    case HEALTH_METER_HIDE:
    case HEALTH_METER_HIDE_FOR_STAR:
        if (mHealthMeterHoldTimer != 0)
            return;
        mHealthMeterY -= METER_SLIDE_STEP;
        if (mHealthMeterY >= METER_HEALTH_Y_HIDDEN)
            return;
        mHealthMeterY = METER_HEALTH_Y_HIDDEN;
        if (mHealthMeterState == HEALTH_METER_HIDE)
            mHealthMeterState = HEALTH_METER_IDLE;
        else
            mHealthMeterState = HEALTH_METER_STAR_HIDDEN;
        return;
    case HEALTH_METER_STAR_HIDDEN:
        if (Event::GetBit(EVENT_COLLECTING_STAR) == 0)
            mHealthMeterState = HEALTH_METER_SHOW;
        return;
    }
}

void dMeter_c::RenderHealthMeter() {
    if (gPlayers[gLocalPlayerId]->IsInsideOfCannon())
        return;

    if (GetOwnerLanguage() == OWNER_LANGUAGE_SPANISH) {
        OAM::Render(0, OAM::HEALTH_METERS_ES[gMeterShownHealth], METER_HEALTH_X, mHealthMeterY, -1, 1, FX32_ONE,
                    FX32_ONE, 0, -1);
        OAM::Render(0, &OAM::HEALTH_METER_BG_ES, METER_HEALTH_X, mHealthMeterY, -1, 1, FX32_ONE, FX32_ONE, 0, -1);
    } else if (GetOwnerLanguage() == OWNER_LANGUAGE_ITALIAN || GetOwnerLanguage() == OWNER_LANGUAGE_FRENCH) {
        OAM::Render(0, OAM::HEALTH_METERS_FR_IT[gMeterShownHealth], METER_HEALTH_X, mHealthMeterY, -1, 1,
                    FX32_ONE, FX32_ONE, 0, -1);
        OAM::Render(0, &OAM::HEALTH_METER_BG_FR_IT, METER_HEALTH_X, mHealthMeterY, -1, 1, FX32_ONE, FX32_ONE, 0,
                    -1);
    } else {
        OAM::Render(0, OAM::HEALTH_METERS[gMeterShownHealth], METER_HEALTH_X, mHealthMeterY, -1, 1, FX32_ONE,
                    FX32_ONE, 0, -1);
        OAM::Render(0, &OAM::HEALTH_METER_BG, METER_HEALTH_X, mHealthMeterY, -1, 1, FX32_ONE, FX32_ONE, 0, -1);
    }

    GX_LoadOBJPltt(&gHealthMeterPalettes[gHealthMeterPaletteOffsets[gMeterShownHealth]], 0x60, 0x20);
}

void dMeter_c::UpdateVsTimer() {
    unsigned int v;

    if (gVsCountdownNumber != 0)
        return;
    if ((unsigned char)(gGamePaused | gLevelClearScreenActive | gVsExitScreenActive) != 0)
        return;

    if (gVsTimerTickTimer != 0)
        gVsTimerTickTimer = gVsTimerTickTimer - gFrameStep;

    if (gGameOverScreenActive != 0)
        return;

    if (gVsTimerTickTimer == 0) {
        gVsTimerTickTimer = METER_VS_TICK_FRAMES;
        mVsTimer -= 1;
        v = mVsTimer;
        if (v <= METER_VS_LAST_UNITS && v != 0)
            Sound_PlayBank2_2D(NCS_SE_SYS_TIMER_T);
        if (mVsTimer == 0) {
            gGameOverScreenActive = 1;
            gVsTimerTickTimer = METER_VS_TIME_UP_FRAMES;
            Sound_PlayBank2_2D(NCS_SE_SYS_FINISH);
            gSubScreenLayers &= ~DISPLAY_LAYER_BG2;
        }
    }

    if (mVsTimer > METER_VS_LAST_UNITS)
        return;
    if (mVsTimerY < METER_VS_TIMER_Y_SLIDE_END) {
        mVsTimerY += METER_SLIDE_STEP;
    } else {
        mVsTimerY = METER_VS_TIMER_Y_FINAL;
    }
}

void dMeter_c::RenderVsTimer() {
    int t = mVsTimer;

    if ((unsigned char)(gGamePaused | gLevelClearScreenActive | gVsExitScreenActive) == 0) {
        if (GetOwnerLanguage() == OWNER_LANGUAGE_SPANISH) {
            OAM::Render(0, &OAM::VS_TIME_ES, METER_VS_CAPTION_X, METER_VS_CAPTION_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
        } else if (GetOwnerLanguage() == OWNER_LANGUAGE_ITALIAN) {
            OAM::Render(0, &OAM::VS_TIME_IT, METER_VS_CAPTION_X, METER_VS_CAPTION_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
        } else if (GetOwnerLanguage() == OWNER_LANGUAGE_GERMAN) {
            OAM::Render(0, &OAM::VS_TIME_DE, METER_VS_CAPTION_X, METER_VS_CAPTION_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
        } else if (GetOwnerLanguage() == OWNER_LANGUAGE_FRENCH) {
            OAM::Render(0, &OAM::VS_TIME_FR, METER_VS_CAPTION_X, METER_VS_CAPTION_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
        } else {
            OAM::Render(0, &OAM::VS_TIME, METER_VS_CAPTION_X, METER_VS_CAPTION_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
        }
    }

    if (gGameOverScreenActive == 0) {
        int pal = (mVsTimer <= METER_VS_WARNING_UNITS) ? METER_VS_WARNING_PALETTE : -1;
        unsigned short tens = t / 10;
        if (tens != 0) {
            OAM::Render(false, OAM::VS_YELLOW_NUMBERS[tens], METER_VS_TENS_X, mVsTimerY, pal, -1, 0);
            OAM::Render(false, OAM::VS_YELLOW_NUMBERS[t % 10], METER_VS_ONES_X, mVsTimerY, pal, -1, 0);
        } else {
            int ones = t % 10;
            if (ones > METER_VS_LAST_UNITS) {
                OAM::Render(0, OAM::VS_YELLOW_NUMBERS[ones], METER_VS_SINGLE_DIGIT_X, mVsTimerY, -1, -1, FX32_ONE, 0);
            } else {
                OAM::Render(false, OAM::VS_RED_NUMBERS[METER_VS_LAST_UNITS - ones], METER_VS_ONES_X, mVsTimerY, -1, -1, 0);
            }
        }
    } else {
        if (GetOwnerLanguage() == OWNER_LANGUAGE_SPANISH) {
            OAM::Render(0, &OAM::VS_TIME_UP_ES, METER_VS_TIME_UP_X, mVsTimerY, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
        } else if (GetOwnerLanguage() == OWNER_LANGUAGE_ITALIAN) {
            OAM::Render(0, &OAM::VS_TIME_UP_IT, METER_VS_TIME_UP_X, mVsTimerY, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
        } else if (GetOwnerLanguage() == OWNER_LANGUAGE_GERMAN) {
            OAM::Render(0, &OAM::VS_TIME_UP_DE, METER_VS_TIME_UP_X, mVsTimerY, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
        } else if (GetOwnerLanguage() == OWNER_LANGUAGE_FRENCH) {
            OAM::Render(0, &OAM::VS_TIME_UP_FR, METER_VS_TIME_UP_X, mVsTimerY, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
        } else {
            OAM::Render(0, &OAM::VS_TIME_UP, METER_VS_TIME_UP_X, mVsTimerY, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
        }
    }
}

void dMeter_c::RenderCoinCount() {
    if (IsVsMode()) {
        int sb = METER_STAR_X;
        CalculateDigits(gNumCoins[gLocalPlayerId]);
        for (int i = METER_NUM_DIGITS - 1; i >= 0; i--) {
            signed char d = mDigits[i];
            if (d >= 0) {
                OAM::Render(true, OAM::NUMBERS[d], sb, METER_DIGIT_Y, -1, 1, 0);
                sb -= METER_DIGIT_WIDTH;
            }
        }
        OAM::Render(true, &OAM::TIMES, sb, METER_ICON_Y, -1, 1, 0);
        OAM::Render(true, &OAM::COIN, sb - METER_ICON_WIDTH, METER_DIGIT_Y, -1, 1, 0);
    } else {
        if (SublevelToLevel(gCurrentSublevel) == COURSE_CASTLE)
            return;
        int i;
        int sb = METER_STAR_X;
        CalculateDigits(gNumCoins[gLocalPlayerId]);
        for (i = METER_NUM_DIGITS - 1; i >= 0; i--) {
            signed char d = mDigits[i];
            if (d >= 0) {
                OAM::Render(false, OAM::NUMBERS[d], sb, METER_DIGIT_Y, -1, 1, 0);
                sb -= METER_DIGIT_WIDTH;
            }
        }
        OAM::Render(false, &OAM::TIMES, sb, METER_ICON_Y, -1, 1, 0);
        OAM::Render(false, &OAM::COIN, sb - METER_ICON_WIDTH, METER_DIGIT_Y, -1, 1, 0);
    }
}

void dMeter_c::RenderRedCoins() {
    int idx = gLocalPlayerId;
    int flag = gNumStageStars[idx];
    int count = (unsigned char)gNumRedCoins[idx];
    int sl = flag ? METER_RED_COIN_Y_LOWERED : METER_ICON_Y;
    for (int i = 0; i < count; i++) {
        OAM::Render(false, &OAM::RED_COIN, METER_ICON_ROW_X + i * METER_RED_COIN_STEP, sl, -1, 1, 0);
    }
}

void dMeter_c::RenderStarCount() {
    int x = mStarCountX;
    int i;

    if (IsVsMode()) {
        CalculateDigits(gNumStageStars[gLocalPlayerId]);
        for (i = METER_NUM_DIGITS - 1; i >= 0; i--) {
            if (mDigits[i] >= 0) {
                OAM::Render(false, OAM::NUMBERS[mDigits[i]], x, METER_DIGIT_Y, -1, 1, 0);
                x -= METER_DIGIT_WIDTH;
            }
        }
        OAM::Render(false, &OAM::TIMES, x, METER_ICON_Y, -1, 1, 0);
        OAM::Render(false, &OAM::POWER_STAR, x - METER_ICON_WIDTH, METER_ICON_Y, -1, 1, 0);
        return;
    }

    CalculateDigits(NumStars());

    {
        unsigned char mode = gPrevReturnState;
        if ((mode != LEVEL_RETURN_DEATH && gMeterCounterSlideState == COUNTER_SLIDE_SHOWN) ||
            (mode == LEVEL_RETURN_EXIT && gMeterCounterSlideState >= COUNTER_SLIDE_IN &&
             gMeterCounterSlideState < COUNTER_SLIDE_RETURN)) {
            if (!StarCountVisible()) {
                return;
            }
            for (i = METER_NUM_DIGITS - 1; i >= 0; i--) {
                if (mDigits[i] >= 0) {
                    OAM::Render(false, OAM::NUMBERS[mDigits[i]], x, METER_DIGIT_Y, -1, 1, 0);
                    x -= METER_DIGIT_WIDTH;
                }
            }
            OAM::Render(false, &OAM::TIMES, x, METER_ICON_Y, -1, 1, 0);
            OAM::Render(false, &OAM::POWER_STAR, x - METER_ICON_WIDTH, METER_ICON_Y, -1, 1, 0);
            return;
        }
    }

    for (i = METER_NUM_DIGITS - 1; i >= 0; i--) {
        if (mDigits[i] >= 0) {
            OAM::Render(true, OAM::NUMBERS[mDigits[i]], x, METER_DIGIT_Y, -1, 1, 0);
            x -= METER_DIGIT_WIDTH;
        }
    }
    OAM::Render(true, &OAM::TIMES, x, METER_ICON_Y, -1, 1, 0);
    OAM::Render(true, &OAM::POWER_STAR, x - METER_ICON_WIDTH, METER_ICON_Y, -1, 1, 0);
}

void dMeter_c::RenderSilverStars() {
    int sl = 0;
    unsigned short n = (short)gNumStageStars[gLocalPlayerId];
    int sb;
    if (sl < n) {
        sb = METER_ICON_ROW_X;
        do {
            OAM::Render(0, &OAM::SILVER_STAR, sb, METER_ICON_Y, -1, 1, 0);
            sl++;
            sb += METER_SILVER_STAR_STEP;
        } while (sl < n);
    }
}

void dMeter_c::RenderCameraButtons() {
    int idx = gActivePlayerSlot;
    u8 mode = gControllerInputs[idx].mode;
    dCamera_c *cam = gCamera;
    u8 t = gZoomButtonActiveTimer;

    if (t != 0)
        gZoomButtonActiveTimer = t - gFrameStep;

    if (gNextActorUpdateMask & ACTOR_UPDATE_MASK_STAGE_ENDING)
        return;

    if (cam->mFlags & CAMERA_FLAG_USER_TURN) {
        if (mode == 0) {
            if (gControllerInputs[idx].held & PAD_BUTTON_L) {
                OAM::RenderSub(&OAM::CAM_BUTTON_L_PRESSED, METER_CAM_L_LEFT_X, METER_CAM_ROW_Y, -1, 1);
                OAM::RenderSub(&OAM::CAM_BUTTON_L_PRESSED, METER_CAM_L_RIGHT_X, METER_CAM_ROW_Y, -1, 1);
            } else {
                OAM::RenderSub(&OAM::CAM_BUTTON_L, METER_CAM_L_LEFT_X, METER_CAM_ROW_Y, -1, 1);
                OAM::RenderSub(&OAM::CAM_BUTTON_L, METER_CAM_L_RIGHT_X, METER_CAM_ROW_Y, -1, 1);
            }
            if (gControllerInputs[gActivePlayerSlot].held & PAD_BUTTON_R) {
                OAM::RenderSub(&OAM::CAM_BUTTON_R_PRESSED, METER_CAM_R_LEFT_X, METER_CAM_ROW_Y, -1, 1);
                OAM::RenderSub(&OAM::CAM_BUTTON_R_PRESSED, METER_CAM_R_RIGHT_X, METER_CAM_ROW_Y, -1, 1);
            } else {
                OAM::RenderSub(&OAM::CAM_BUTTON_R, METER_CAM_R_LEFT_X, METER_CAM_ROW_Y, -1, 1);
                OAM::RenderSub(&OAM::CAM_BUTTON_R, METER_CAM_R_RIGHT_X, METER_CAM_ROW_Y, -1, 1);
            }
        } else if (mode == CONTROLLER_MODE_DUAL_HAND) {
            if (gControllerInputs[idx].held & PAD_BUTTON_L) {
                OAM::RenderSub(&OAM::S_CAM_BUTTON_L_PRESSED, METER_CAM_L_RIGHT_X, METER_CAM_S_ROW_Y, -1, 1);
            } else {
                OAM::RenderSub(&OAM::S_CAM_BUTTON_L, METER_CAM_L_RIGHT_X, METER_CAM_S_ROW_Y, -1, 1);
            }
            if (gControllerInputs[gActivePlayerSlot].held & PAD_BUTTON_R) {
                OAM::RenderSub(&OAM::S_CAM_BUTTON_R_PRESSED, METER_CAM_R_RIGHT_X, METER_CAM_S_ROW_Y, -1, 1);
            } else {
                OAM::RenderSub(&OAM::S_CAM_BUTTON_R, METER_CAM_R_RIGHT_X, METER_CAM_S_ROW_Y, -1, 1);
            }
        }
    }

    if (mode == 0)
        return;
    if (gMsgBoxOpen != 0)
        return;

    int y = (mode == CONTROLLER_MODE_TOUCH) ? METER_CAM_ROW_Y : METER_CAM_ZOOM_ROW_Y_DUAL;
    if (mode == 1) {
        if (gZoomButtonActiveTimer != 0) {
            OAM::RenderSub(&OAM::CAM_ZOOM_BUTTON_PRESSED, METER_CAM_R_RIGHT_X, y, -1, 1);
            return;
        }
        OAM::RenderSub(&OAM::CAM_ZOOM_BUTTON, METER_CAM_R_RIGHT_X, y, -1, 1);
        return;
    }
    if (gZoomButtonActiveTimer != 0) {
        OAM::RenderSub(&OAM::S_CAM_ZOOM_BUTTON_PRESSED, METER_CAM_R_RIGHT_X, y, -1, 1);
        return;
    }
    OAM::RenderSub(&OAM::S_CAM_ZOOM_BUTTON, METER_CAM_R_RIGHT_X, y, -1, 1);
}

void dMeter_c::RenderLifeCount() {
    unsigned char idx = gLocalPlayerId;
    daPly_c *player = gPlayers[idx];
    unsigned char state = gMeterCounterSlideState;

    if (state >= COUNTER_SLIDE_IN && state < COUNTER_SLIDE_RETURN) {
        OAM::Render(0, OAM::LIFE_ICONS[player->mCharacter], mLifeCountX, METER_ICON_Y, -1, 1, FX32_ONE, FX32_ONE,
                    0, -1);
        OAM::Render(false, &OAM::TIMES, mLifeCountX + METER_ICON_WIDTH, METER_ICON_Y, -1, 1, 0);
        CalculateDigits(gNumLives);
        int x = mLifeCountX + METER_LIFE_DIGITS_X;
        for (int i = 0; i < METER_NUM_DIGITS; i++) {
            signed char d = mDigits[i];
            if (d >= 0) {
                OAM::Render(false, OAM::NUMBERS[d], x, METER_DIGIT_Y, -1, 1, 0);
                x += METER_DIGIT_WIDTH;
            }
        }
    } else {
        OAM::RenderSub(OAM::LIFE_ICONS[player->mCharacter], mLifeCountX, METER_ICON_Y, -1, 1);
        OAM::Render(true, &OAM::TIMES, mLifeCountX + METER_ICON_WIDTH, METER_ICON_Y, -1, 1, 0);
        CalculateDigits(gNumLives);
        int i;
        int x = mLifeCountX + METER_LIFE_DIGITS_X;
        for (i = 0; i < METER_NUM_DIGITS; i++) {
            signed char d = mDigits[i];
            if (d >= 0) {
                OAM::Render(true, OAM::NUMBERS[d], x, METER_DIGIT_Y, -1, 1, 0);
                x += METER_DIGIT_WIDTH;
            }
        }
    }
}

void dMeter_c::CalculateDigits(unsigned short value) {
    int flag = 0;
    int i;
    for (i = 0; i < METER_NUM_DIGITS; i++) {
        int digit = value / gMeterDecimalDivisors[i];
        if (digit == 0 && flag == 0 && i != METER_NUM_DIGITS - 1) {
            mDigits[i] = -1;
        } else {
            mDigits[i] = digit;
            flag = 1;
        }
        value = value % gMeterDecimalDivisors[i];
    }
}

void dMeter_c::RenderTimeTimer() {
    unsigned long long t;
    unsigned long long min;
    unsigned long long sec;
    unsigned long long centi;

    if (gShowRaceTimer == 0)
        return;

    t = gRaceTimer.GetTime() << 6;
    sec = t / METER_CLOCK_TICKS_PER_SECOND;
    centi = t / METER_CLOCK_TICKS_PER_MS % 1000 / 10;
    min = sec / 60;
    sec = sec % 60;

    if (min >= 100) {
        min = 99;
        sec = 59;
        centi = 99;
    }

    if (min / 10 != 0) {
        if (GetOwnerLanguage() == OWNER_LANGUAGE_SPANISH || GetOwnerLanguage() == OWNER_LANGUAGE_ITALIAN || GetOwnerLanguage() == OWNER_LANGUAGE_FRENCH) {
            OAM::Render(0, &OAM::TIME_FR_IT_ES, 0xa4, 0x1e, -1, 1, FX32_ONE, FX32_ONE, 0, -1);
        } else {
            OAM::Render(0, &OAM::TIME, 0xa4, 0x1e, -1, 1, FX32_ONE, FX32_ONE, 0, -1);
        }
        OAM::Render(false, OAM::NUMBERS[min / 10], 0xb8, 0x16, -1, 1, 0);
    } else {
        if (GetOwnerLanguage() == OWNER_LANGUAGE_SPANISH || GetOwnerLanguage() == OWNER_LANGUAGE_ITALIAN || GetOwnerLanguage() == OWNER_LANGUAGE_FRENCH) {
            OAM::Render(0, &OAM::TIME_FR_IT_ES, 0xac, 0x1e, -1, 1, FX32_ONE, FX32_ONE, 0, -1);
        } else {
            OAM::Render(0, &OAM::TIME, 0xac, 0x1e, -1, 1, FX32_ONE, FX32_ONE, 0, -1);
        }
    }

    OAM::Render(false, OAM::NUMBERS[min % 10], 0xc0, 0x16, -1, 1, 0);
    OAM::Render(false, &OAM::MINUTES, 0xc4, 0x1e, -1, 1, 0);
    OAM::Render(false, OAM::NUMBERS[sec / 10], 0xcf, 0x16, -1, 1, 0);
    OAM::Render(false, OAM::NUMBERS[sec % 10], 0xd7, 0x16, -1, 1, 0);
    OAM::Render(false, &OAM::SECONDS, 0xdb, 0x1e, -1, 1, 0);
    OAM::Render(false, OAM::NUMBERS[centi / 10], 0xe8, 0x16, -1, 1, 0);
    OAM::Render(false, OAM::NUMBERS[centi % 10], 0xf0, 0x16, -1, 1, 0);
}
