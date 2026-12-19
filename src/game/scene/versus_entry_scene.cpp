#pragma defer_codegen off

#include "game/scene/versus_entry_scene.h"
#include "game/stage/area_ids.h"
#include "engine/render/sprite_oam.h"
#include "engine/render/sprite_attributes.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/hw/io_registers.h"
#include "engine/math/approach_helpers.h"

extern "C" {
void DecompressLZ16(void *, void *);
void Deallocate(void *);

extern unsigned char gVsCourseIndex;

extern int Link_IsNotHost(void);

int GetLanguageIndex(void);

extern OamAttr *sChoiceIconSprites[];
extern OamAttr sLeftArrowSprite[];
extern OamAttr sRightArrowSprite[];
extern OamAttr *sCharacterIconSprites[];
}

dScEntry_c::~dScEntry_c() {}

dScEntry_c::icon_c::~icon_c() {}

OamAnimation::~OamAnimation() {}

void dScEntry_c::icon_c::Render() {
    volatile s16 xy[2];
    u16 *screenMap;
    int paletteBits;
    int row;
    int column;
    int halfWidth;
    int halfHeight;
    void *sprite;
    int y;
    int x;

    xy[0] = mX;
    xy[1] = mY;

    switch (mParamA) {
    case ENTRY_ICON_COURSE_CHOICE: {
        int spriteIndex;
        void *spriteData;
        int scale;

        spriteIndex = mParamB;
        if (mOn == 0) {
            if (mReady != 0)
                spriteIndex += ENTRY_NUM_VS_COURSES;
        }
        spriteData = (void *)sChoiceIconSprites[spriteIndex];

        scale = mPressTimer;
        if (scale <= 0) {
            scale = FX32_CONST(1.0);
        } else if (scale < ENTRY_COURSE_PRESS_FRAMES / 2) {
            scale = (scale << 8) + FX32_ONE;
        } else {
            scale = ((ENTRY_COURSE_PRESS_FRAMES - scale) << 8) + FX32_ONE;
        }

        OAM::Render(1, (OamAttr *)spriteData, xy[0], xy[1], -1, -1, scale, scale, 0, -1);
        return;
    }

    case ENTRY_ICON_OPTION_ROW:
    case ENTRY_ICON_SOUND_MODE:
    case ENTRY_ICON_BACKLIGHT_SWITCH:
        paletteBits = (mOn != 0) ? ENTRY_PLTT_OPTION_ON : ENTRY_PLTT_OPTION_OFF;
        if (0) {
        case ENTRY_ICON_HALF_BUTTON:
        case ENTRY_ICON_UNUSED_PANEL:
        case ENTRY_ICON_WIDE_BUTTON:
        case ENTRY_ICON_CENTER_BUTTON:
            paletteBits = (mOn != 0) ? ENTRY_PLTT_BUTTON_ON : ENTRY_PLTT_BUTTON_OFF;
        }
        halfWidth = mHalfW;
        screenMap = (u16 *)G2S_GetBG2ScrPtr();
        x = mX;
        halfHeight = mHalfH;
        x -= halfWidth;
        x >>= 3;
        screenMap += x;
        y = mY;
        y -= halfHeight;
        screenMap += (y >> 3) << 5;
        for (row = 0; row < mHalfH >> 2; row++) {
            for (column = 0; column < halfWidth >> 2; column++) {
                screenMap[column] = (u16)(paletteBits | (screenMap[column] & ENTRY_SCR_NO_PALETTE));
                halfWidth = mHalfW;
            }
            screenMap += ENTRY_SCR_WIDTH_TILES;
        }
        return;

    case ENTRY_ICON_LEFT_ARROW:
        if (mOn != 0)
            xy[0] = (s16)(xy[0] - ENTRY_ARROW_NUDGE);
        sprite = sLeftArrowSprite;
        break;

    case ENTRY_ICON_RIGHT_ARROW:
        if (mOn != 0)
            xy[0] = (s16)(xy[0] + ENTRY_ARROW_NUDGE);
        sprite = sRightArrowSprite;
        break;

    case ENTRY_ICON_COURSE_MARKER:
        if (Link_IsNotHost() != 0 && mParamB >= ENTRY_MAX_PLAYERS)
            return;
        sprite = sCharacterIconSprites[mParamB];
        break;

    case ENTRY_ICON_SOUND_CAPTION:
    case ENTRY_ICON_BACKLIGHT_CAPTION:
    case ENTRY_ICON_LEFT_BUTTON:
    default:
        return;
    }

    OAM ::RenderSub((OamAttr *)sprite, xy[0], xy[1]);
}

void dScEntry_c::icon_c::Behavior() {
    if (mParamA == ENTRY_ICON_COURSE_MARKER) {
        if (mParamB == gVsCourseIndex) {
            ApproachLinear2(mY, ENTRY_MARKER_SHOWN_Y, ENTRY_MARKER_SPEED);
        } else {
            if (ApproachLinear2(mY, -ENTRY_MARKER_HIDDEN_Y, ENTRY_MARKER_SPEED) != 0)
                mParamB = gVsCourseIndex;
        }
    }
    dThIcon_c::Behavior();
}

void dScEntry_c::icon_c::Place(int type, int index, s16 x, s16 y) {
    int touchKind;
    int widthLanguage, heightLanguage;
    mParamA = type;
    mParamB = index;
    touchKind = (mParamA < ENTRY_ICON_COURSE_CHOICE)   ? ENTRY_TOUCH_ON_ENTER
                : (mParamA < ENTRY_ICON_COURSE_MARKER) ? ENTRY_TOUCH_ON_NEW_TOUCH
                                                       : ENTRY_TOUCH_NEVER;
    if (type == ENTRY_ICON_SOUND_CAPTION) {
        widthLanguage = GetLanguageIndex();
        heightLanguage = GetLanguageIndex();
        dThIcon_c::Place(touchKind, x, y, sSoundCaptionHalfExtentsByLanguage[widthLanguage].w,
                         sSoundCaptionHalfExtentsByLanguage[heightLanguage].h);
    } else if (type == ENTRY_ICON_BACKLIGHT_CAPTION) {
        widthLanguage = GetLanguageIndex();
        heightLanguage = GetLanguageIndex();
        dThIcon_c::Place(touchKind, x, y, sBacklightCaptionHalfExtentsByLanguage[widthLanguage].w,
                         sBacklightCaptionHalfExtentsByLanguage[heightLanguage].h);
    } else if (type == ENTRY_ICON_CENTER_BUTTON) {
        widthLanguage = GetLanguageIndex();
        heightLanguage = GetLanguageIndex();
        dThIcon_c::Place(touchKind, x, y, sCenterButtonHalfExtentsByLanguage[widthLanguage].w,
                         sCenterButtonHalfExtentsByLanguage[heightLanguage].h);
    } else {
        dThIcon_c::Place(touchKind, x, y, sIconHalfExtents[type].w, sIconHalfExtents[type].h);
    }
}

void dScEntry_c::graphCallback_c::Init(dScEntry_c *scene, int screenBase) {
    entryScene = scene;
    bg2ScreenBase = screenBase;
}

void dScEntry_c::graphCallback_c::SetBg2ScreenBase(int screenBase) {
    bg2ScreenBase = screenBase;
}

void dScEntry_c::graphCallback_c::QueueBg2Screen(void *screen) {
    if (compressedBg2Screen == 0)
        compressedBg2Screen = screen;
}

int dScEntry_c::graphCallback_c::GraphCallback2() {
    u16 value = (u16)(REG_DB_BG2CNT & ~ENTRY_BGCNT_SCRBASE_MASK);
    REG_DB_BG2CNT = value | (bg2ScreenBase << 8);

    if (compressedBg2Screen != 0) {
        unsigned short *screen = (unsigned short *)G2S_GetBG2ScrPtr();
        DecompressLZ16(compressedBg2Screen, screen);
        Deallocate(compressedBg2Screen);
        compressedBg2Screen = 0;
    }

    if (entryScene != 0)
        entryScene->RenderIcons();

    return 1;
}

dScEntry_c::graphCallback_c::graphCallback_c() : compressedBg2Screen(0), entryScene(0) {}

void dScEntry_c::RenderIcons() {
    int iconCount = mIconCount;
    int iconIndex = 0;
    if (iconCount <= 0)
        return;
    icon_c *icon = mIcons;
    do {
        icon->Render();
        iconCount = mIconCount;
        iconIndex++;
        icon++;
    } while (iconIndex < iconCount);
}

extern "C" {
int Session_GetSlotOfRank(int val);
}
extern u8 gSessionPlayerCount;

static inline void SetPalette(u16 *entry, u16 pal) {
    *entry = (*entry & ENTRY_SCR_NO_PALETTE) | (u16)(pal << 12);
}

void dScEntry_c::SetSlotBorderPalette(int slot, int dim) {
    int players = gSessionPlayerCount;
    u16 *map = (u16 *)G2_GetBG1ScrPtr();
    u16 pal = Session_GetSlotOfRank(slot) + ENTRY_PLAYER_PLTT_BASE;
    u16 *p;
    int i;
    int n = ENTRY_MAX_PLAYERS - players;
    int offset = slot * (n * 0x20 + 0xa0) + (n * 0x40 + 0x84);

    p = map + offset;
    if (dim)
        pal -= ENTRY_BORDER_DIM_PLTT;

    SetPalette(&p[ENTRY_SCR_ROW_1], pal);
    SetPalette(&p[ENTRY_SCR_ROW_2], pal);
    SetPalette(&p[ENTRY_SCR_ROW_1 + ENTRY_SLOT_BORDER_WIDTH - 1], pal);
    SetPalette(&p[ENTRY_SCR_ROW_2 + ENTRY_SLOT_BORDER_WIDTH - 1], pal);
    for (i = 0; i < ENTRY_SLOT_BORDER_WIDTH; i++) {
        SetPalette(&p[0], pal);
        SetPalette(&p[ENTRY_SCR_ROW_3], pal);
        p++;
    }
}

extern "C" {
extern u8 sScoreRowStartX[4];
extern OamAttr sScoreStarIconSprite[];
extern OamAttr sDigitSprite[];
extern OamAttr sScoreCoinIconSprite[];
extern s8 gNumStageStars[];
extern s16 gNumCoins[];
extern char gDebugSettings[];
}

static inline int EntryPlayerIndex(int slot) {
    return Session_GetSlotOfRank(slot);
}

void dScEntry_c::RenderPlayerScores() {
    int count = gSessionPlayerCount;
    int stride;
    int tens;
    int hundreds;
    int i;
    int d = ENTRY_MAX_PLAYERS - count;
    int xbase;
    xbase = sScoreRowStartX[d];
    stride = (d * 16) + ENTRY_SCORE_STRIDE;
    for (i = 0; i < count; i++) {
        int *p;
        int pid = EntryPlayerIndex(i);
        OAM::Render(false, sScoreStarIconSprite, xbase + i * stride, ENTRY_SCORE_STAR_ROW_Y, -1, -1, FX32_ONE, FX32_ONE, 0,
                    -1);
        p = (int *)OAM::Render(false, sDigitSprite, xbase + ENTRY_SCORE_STAR_NUMBER_DX + i * stride, ENTRY_SCORE_STAR_ROW_Y, -1, -1,
                               FX32_ONE, 0);
        if (p != 0) {
            int *q = p + 1;
            int val = *q;
            *q = (val & (~ENTRY_OAM_TILE_MASK)) | ((gNumStageStars[pid] + (((u32)(val << 22)) >> 22)) & ENTRY_OAM_TILE_MASK);
        }
        OAM::Render(false, sScoreCoinIconSprite, xbase + i * stride, ENTRY_SCORE_COIN_ROW_Y, -1, -1, FX32_ONE, FX32_ONE, 0,
                    -1);
        {
            int n;
            int dx = ENTRY_SCORE_COIN_NUMBER_DX;
            int rem;
            n = (*((int *)(gDebugSettings + DEBUG_SETTINGS_WIN_COUNT_ADD))) + gNumCoins[pid];
            hundreds = n / ENTRY_SCORE_MODULUS;
            rem = n % ENTRY_SCORE_MODULUS;
            tens = rem / ENTRY_SCORE_BASE;
            if (hundreds != 0) {
                p = (int *)OAM::Render(false, sDigitSprite, xbase + ENTRY_SCORE_COIN_NUMBER_DX + i * stride, ENTRY_SCORE_COIN_ROW_Y, -1,
                                       -1, FX32_ONE, 0);
                if (p != 0) {
                    int *q = p + 1;
                    int val = *q;
                    *q = (val & (~ENTRY_OAM_TILE_MASK)) | ((hundreds + (((u32)(val << 22)) >> 22)) & ENTRY_OAM_TILE_MASK);
                }
                dx = dx + ENTRY_DIGIT_ADVANCE;
            } else {
                dx = dx + ENTRY_DIGIT_GAP_ADVANCE;
            }
            if ((tens != 0) || (hundreds != 0)) {
                p = (int *)OAM::Render(false, sDigitSprite, xbase + dx + i * stride, ENTRY_SCORE_COIN_ROW_Y, -1,
                                       -1, FX32_ONE, 0);
                if (p != 0) {
                    int *q = p + 1;
                    int val = *q;
                    *q = (val & (~ENTRY_OAM_TILE_MASK)) | ((tens + (((u32)(val << 22)) >> 22)) & ENTRY_OAM_TILE_MASK);
                }
                dx = dx + ENTRY_DIGIT_ADVANCE;
            } else {
                dx = dx + ENTRY_DIGIT_GAP_ADVANCE;
            }
            p = (int *)OAM::Render(false, sDigitSprite, xbase + dx + i * stride, ENTRY_SCORE_COIN_ROW_Y, -1, -1,
                                   FX32_ONE, 0);
            if (p != 0) {
                int *q = p + 1;
                int val = *q;
                *q = (val & (~ENTRY_OAM_TILE_MASK)) | (((((u32)(val << 22)) >> 22) + (rem % ENTRY_SCORE_BASE)) & ENTRY_OAM_TILE_MASK);
            }
        }
    }
}

extern "C" {
OamAttr sEntryAnimSprites[6] = {
    {0x8018, 0x0008, 0xe282, 0x0000},
    {0x0018, 0x41f8, 0xe280, 0xffff},
    {0x0010, 0x001d, 0xe11d, 0x0000},
    {0x0009, 0x0013, 0xe11e, 0xffff},
    {0x0010, 0x11cb, 0xe11d, 0x0000},
    {0x0009, 0x11d5, 0xe11e, 0xffff},
};
}

extern "C" {
OamAttr sChoiceIcon3Sprite[1] = {
    {0x00e0, 0xc1e0, 0x8090, 0xffff},
};
OamAttr sChoiceIcon2Sprite[1] = {
    {0x00e0, 0xc1e0, 0x6080, 0xffff},
};
OamAttr sLeftArrowSprite[1] = {
    {0x00f8, 0x41f8, 0xf590, 0xffff},
};
OamAttr sRightArrowSprite[1] = {
    {0x00f8, 0x41f8, 0xf5d0, 0xffff},
};
OamAttr sChoiceIcon1Sprite[1] = {
    {0x00e0, 0xc1e0, 0x4090, 0xffff},
};
OamAttr sScoreStarIconSprite[1] = {
    {0x00f0, 0x81f0, 0x948a, 0xffff},
};
OamAttr sScoreCoinIconSprite[1] = {
    {0x00f8, 0x41f8, 0x049a, 0xffff},
};
OamAttr sChoiceIcon0Sprite[1] = {
    {0x00e0, 0xc1e0, 0x2080, 0xffff},
};
OamAttr sCharacterIconSpriteSets[16] = {
    {0x40f0, 0xc180, 0xe200, 0x0000}, {0x40f0, 0xc1c0, 0xe208, 0x0000},
    {0x40f0, 0xc000, 0xe210, 0x0000}, {0x40f0, 0xc040, 0xe218, 0xffff},
    {0x40f0, 0xc180, 0xe280, 0x0000}, {0x40f0, 0xc1c0, 0xe288, 0x0000},
    {0x40f0, 0xc000, 0xe290, 0x0000}, {0x40f0, 0xc040, 0xe298, 0xffff},
    {0x40f0, 0xc180, 0xe300, 0x0000}, {0x40f0, 0xc1c0, 0xe308, 0x0000},
    {0x40f0, 0xc000, 0xe310, 0x0000}, {0x40f0, 0xc040, 0xe318, 0xffff},
    {0x40f0, 0xc180, 0xe380, 0x0000}, {0x40f0, 0xc1c0, 0xe388, 0x0000},
    {0x40f0, 0xc000, 0xe390, 0x0000}, {0x40f0, 0xc040, 0xe398, 0xffff},
};
OamAttr sCharacterIconStartSprites[8] = {
    {0x40f8, 0x8180, 0x1040, 0x0000}, {0x40f8, 0x81a0, 0x1044, 0x0000},
    {0x40f8, 0x81c0, 0x1048, 0x0000}, {0x40f8, 0x81e0, 0x104c, 0x0000},
    {0x40f8, 0x8000, 0x1050, 0x0000}, {0x40f8, 0x8020, 0x1054, 0x0000},
    {0x40f8, 0x8040, 0x1058, 0x0000}, {0x40f8, 0x8060, 0x105c, 0xffff},
};
OamAttr sChoiceIconAltSprites[36] = {
    {0x00e0, 0xc1e0, 0x2088, 0x0000}, {0x40e8, 0x81e8, 0x3180, 0x0000},
    {0x00e8, 0x4008, 0x3184, 0x0000}, {0x40f8, 0x41e8, 0x31c0, 0x0000},
    {0x40f8, 0x0008, 0x31c4, 0x0000}, {0x4000, 0x81e8, 0x3186, 0x0000},
    {0x0000, 0x4008, 0x318a, 0x0000}, {0x4010, 0x41e8, 0x31c6, 0x0000},
    {0x4010, 0x0008, 0x31ca, 0xffff}, {0x00e0, 0xc1e0, 0x2088, 0x0000},
    {0x40e8, 0x81e8, 0x519a, 0x0000}, {0x00e8, 0x4008, 0x519e, 0x0000},
    {0x40f8, 0x41e8, 0x51da, 0x0000}, {0x40f8, 0x0008, 0x51de, 0x0000},
    {0x4000, 0x81e8, 0x5194, 0x0000}, {0x0000, 0x4008, 0x5198, 0x0000},
    {0x4010, 0x41e8, 0x51d4, 0x0000}, {0x4010, 0x0008, 0x51d8, 0xffff},
    {0x00e0, 0xc1e0, 0x2088, 0x0000}, {0x40e8, 0x81e8, 0x7180, 0x0000},
    {0x00e8, 0x4008, 0x7184, 0x0000}, {0x40f8, 0x41e8, 0x71c0, 0x0000},
    {0x40f8, 0x0008, 0x71c4, 0x0000}, {0x4000, 0x81e8, 0x7186, 0x0000},
    {0x0000, 0x4008, 0x718a, 0x0000}, {0x4010, 0x41e8, 0x71c6, 0x0000},
    {0x4010, 0x0008, 0x71ca, 0xffff}, {0x00e0, 0xc1e0, 0x2088, 0x0000},
    {0x40e8, 0x81e8, 0x919a, 0x0000}, {0x00e8, 0x4008, 0x919e, 0x0000},
    {0x40f8, 0x41e8, 0x91da, 0x0000}, {0x40f8, 0x0008, 0x91de, 0x0000},
    {0x4000, 0x81e8, 0x9194, 0x0000}, {0x0000, 0x4008, 0x9198, 0x0000},
    {0x4010, 0x41e8, 0x91d4, 0x0000}, {0x4010, 0x0008, 0x91d8, 0xffff},
};
OamAttr *sCharacterIconSprites[5] = {sCharacterIconSpriteSets, &sCharacterIconSpriteSets[4],
                                   &sCharacterIconSpriteSets[8], &sCharacterIconSpriteSets[12],
                                   sCharacterIconStartSprites};
OamAttr *sChoiceIconSprites[8] = {
    sChoiceIcon0Sprite, sChoiceIconAltSprites,      sChoiceIcon1Sprite, &sChoiceIconAltSprites[9],
    sChoiceIcon2Sprite, &sChoiceIconAltSprites[18], sChoiceIcon3Sprite, &sChoiceIconAltSprites[27]};
}

#pragma defer_codegen on

extern dScEntry_c::Step sEnterSoloConfirmStep;
extern dScEntry_c::Step sEnterStepFadeOutStep;
extern dScEntry_c::Step sRenderWaitingTextStep;
extern dScEntry_c::Step sEnterResultsStep;
extern dScEntry_c::Step sRenderCourseSelectTitleStep;
extern dScEntry_c::Step sUpdateControlSettingsStep;
extern dScEntry_c::Step sUpdateQuitStep;
extern dScEntry_c::Step sUpdateStepFadeOutStep;
extern dScEntry_c::Step sEnterControlSettingsStep;
extern dScEntry_c::Step sUpdatePlayerSyncStep;
extern dScEntry_c::Step sEnterCourseSelectStep;
extern dScEntry_c::Step sUpdateRematchPromptStep;
extern dScEntry_c::Step sRenderWaitingTextStep2;
extern dScEntry_c::Step sRenderWinCountsStep;
extern dScEntry_c::Step sRenderControlSettingsStep;
extern dScEntry_c::Step sEnterQuitConfirmStep;
extern dScEntry_c::Step sEnterSoloStartStep;
extern dScEntry_c::Step sArmLinkHandshakeStep;
extern dScEntry_c::Step sUpdateQuitConfirmStep;
extern dScEntry_c::Step sUpdateSoloConfirmStep;
extern dScEntry_c::Step sUpdatePlayerSelectIntroStep;
extern dScEntry_c::Step sEnterQuitStep;
extern dScEntry_c::Step sUpdateSoundSettingsStep;
extern dScEntry_c::Step sUpdateRematchSyncStep;
extern dScEntry_c::Step sEnterPlayerSelectIntroStep;
extern dScEntry_c::Step sEnterRematchPromptStep;
extern dScEntry_c::Step sUpdateSettingsSyncStep;
extern dScEntry_c::Step sUpdateRecruitStep;
extern dScEntry_c::Step sUpdateResultsStep;
extern dScEntry_c::Step sRenderSoundSettingsStep;
extern dScEntry_c::Step sUpdateMatchLoadingStep;
extern dScEntry_c::Step sEnterSettingsSyncStep;
extern dScEntry_c::Step sEnterRecruitStep;
extern dScEntry_c::Step sEnterRematchSyncStep;
extern dScEntry_c::Step sRenderResultsStep;
extern dScEntry_c::Step sEnterSoundSettingsStep;
extern dScEntry_c::Step sEnterPlayerSyncStep;
extern dScEntry_c::Step sRenderWinCountsStep2;
extern dScEntry_c::Step sUpdateCourseSelectStep;
extern dScEntry_c::Step sEnterQuitMessageStep;
extern dScEntry_c::Step sEnterMatchLoadingStep;
extern dScEntry_c::Step sUpdateSoloStartStep;
extern dScEntry_c::Step sEnterSessionStartStep;
extern dScEntry_c::Step sRenderRecruitTextStep;
extern dScEntry_c::Step sUpdateStepDelayStep;
extern dScEntry_c::Step sUpdateSessionStartStep;

dScEntry_c::graphCallback_c sEntryGraphCallback;
extern "C" EntryPair sIconHalfExtents[14] __attribute__((aligned(4))) = {
    EntryPair(0x80, 0x10), EntryPair(0x3c, 0x10), EntryPair(0x1c, 0x10), EntryPair(8, 0x10),
    EntryPair(8, 0x10),    EntryPair(0x20, 0x10), EntryPair(0x30, 0x10), EntryPair(0x20, 0x20),
    EntryPair(0x28, 0x10), EntryPair(0x58, 0x10), EntryPair(0x78, 0x10), EntryPair(0x20, 0x10),
    EntryPair(0xa, 0x10),  EntryPair(0, 0)};
extern "C" EntryPair sSoundCaptionHalfExtentsByLanguage[5] __attribute__((aligned(4))) = {
    EntryPair(0x20, 0x10), EntryPair(0x18, 0x10), EntryPair(0x1c, 0x10), EntryPair(0x1c, 0x10),
    EntryPair(0x20, 0x10)};
extern "C" EntryPair sBacklightCaptionHalfExtentsByLanguage[5] __attribute__((aligned(4))) = {
    EntryPair(0x30, 0x10), EntryPair(0x30, 0x10), EntryPair(0x30, 0x10), EntryPair(0x30, 0x10),
    EntryPair(0x18, 0x10)};
extern "C" EntryPair sCenterButtonHalfExtentsByLanguage[5] __attribute__((aligned(4))) = {
    EntryPair(0x20, 0x10), EntryPair(0x20, 0x10), EntryPair(0x28, 0x10), EntryPair(0x20, 0x10),
    EntryPair(0x30, 0x10)};

dScEntry_c::StepSet EntryDelaySteps = {0, sUpdateStepDelayStep, 0};
dScEntry_c::StepSet EntryFadeOutSteps = {sEnterStepFadeOutStep, sUpdateStepFadeOutStep, 0};
dScEntry_c::StepSet sEntryRecruitSteps = {sEnterRecruitStep, sUpdateRecruitStep,
                                           sRenderRecruitTextStep};
dScEntry_c::StepSet sEntrySoloConfirmSteps = {sEnterSoloConfirmStep, sUpdateSoloConfirmStep, 0};
dScEntry_c::StepSet sEntrySessionStartSteps = {sEnterSessionStartStep, sUpdateSessionStartStep,
                                           sRenderWaitingTextStep};
dScEntry_c::StepSet sEntrySoloStartSteps = {sEnterSoloStartStep, sUpdateSoloStartStep, 0};
dScEntry_c::StepSet sEntryPlayerSyncSteps = {sEnterPlayerSyncStep, sUpdatePlayerSyncStep,
                                           sRenderWaitingTextStep2};
dScEntry_c::StepSet EntryPlayerSelectIntroSteps = {sEnterPlayerSelectIntroStep, sUpdatePlayerSelectIntroStep, 0};
dScEntry_c::StepSet EntryCourseSelectSteps = {sEnterCourseSelectStep, sUpdateCourseSelectStep,
                                              sRenderCourseSelectTitleStep};
dScEntry_c::StepSet EntryMatchLoadingSteps = {sEnterMatchLoadingStep, sUpdateMatchLoadingStep, 0};
dScEntry_c::StepSet sEntryArmLinkHandshakeSteps = {0, sArmLinkHandshakeStep, 0};
dScEntry_c::StepSet sEntryResultsSteps = {sEnterResultsStep, sUpdateResultsStep,
                                           sRenderResultsStep};
dScEntry_c::StepSet sEntryRematchPromptSteps = {sEnterRematchPromptStep, sUpdateRematchPromptStep,
                                           sRenderWinCountsStep2};
dScEntry_c::StepSet sEntryRematchSyncSteps = {sEnterRematchSyncStep, sUpdateRematchSyncStep,
                                           sRenderWinCountsStep};
dScEntry_c::StepSet sEntryQuitConfirmSteps = {sEnterQuitConfirmStep, sUpdateQuitConfirmStep, 0};
dScEntry_c::StepSet sEntryQuitSteps = {sEnterQuitStep, sUpdateQuitStep, 0};
dScEntry_c::StepSet sEntryQuitMessageSteps = {sEnterQuitMessageStep, 0, 0};
dScEntry_c::StepSet sEntryControlSettingsSteps = {sEnterControlSettingsStep, sUpdateControlSettingsStep,
                                           sRenderControlSettingsStep};
dScEntry_c::StepSet sEntrySoundSettingsSteps = {sEnterSoundSettingsStep, sUpdateSoundSettingsStep,
                                           sRenderSoundSettingsStep};
dScEntry_c::StepSet sEntrySettingsSyncSteps = {sEnterSettingsSyncStep, sUpdateSettingsSyncStep, 0};

extern "C" u8 sScoreRowStartX[4] = {0x20, 0x2c, 0x48, 0x00};

extern "C" s8 sVsCourseSublevels[4] = {SUBLEVEL_VS_MAIN, SUBLEVEL_VS_ISLAND, SUBLEVEL_PEACH_SLIDER,
                                        SUBLEVEL_VS_CROSS};

extern "C" const s16 sLeftButtonXByLanguage[6] = {0x56, 0x56, 0x4e, 0x56, 0x46, 0x00};
