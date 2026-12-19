#include "base_types.h"
#include "minigame/psyche_out_options.h"
#include "audio/sound_player.h"
#include "nitro/gx/gx_background_control.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"

struct Matrix2x2;

#define mStyle mParamA
#define mVariant mParamB

enum {
    kIconSoundPrev = 0,
    kIconSoundNext = 1,
    kIconSoundMode = 2,
    kIconLightOn = 3,
    kIconLightOff = 4,
    kIconBack = 5,
    kIconSoundLabel = 6,
    kIconLightLabel = 7,
    kIconCount = 8
};

enum {
    kStyleSoundMode = 0,
    kStyleLight = 1,
    kStyleSoundPrev = 2,
    kStyleSoundNext = 3,
    kStyleSoundLabel = 4,
    kStyleLightLabel = 5,
    kStyleBack = 6
};

enum { kPanelShut = 0, kPanelOpen = 1, kPanelClosing = 2 };

enum { kSndMode = 0x64, kSndBack = 0x65, kSndLight = 0x66, kSndReject = 0x67 };

enum { kSubBgBit = 2 };
#define PSOPT_SOUND_ROW_Y        0x38
#define PSOPT_SOUND_MODE_X       0xac
#define PSOPT_SOUND_PREV_X       0x64
#define PSOPT_SOUND_NEXT_X       0xf4
#define PSOPT_LIGHT_ROW_Y        0x68
#define PSOPT_LIGHT_ON_X         0x8c
#define PSOPT_LIGHT_OFF_X        0xcc
#define PSOPT_LABEL_X            0x18
#define PSOPT_BACK_X             0x80
#define PSOPT_BACK_Y             0xa8
#define PSOPT_CLOSE_FRAMES       20
#define PSOPT_LAST_SOUND_MODE    2
#define PSOPT_PRESS_SHIFT        2
#define PSOPT_MODE_SCREEN_OFFSET 0x19e
#define PSOPT_MODE_FIRST_TILE    0x13
#define PSOPT_SCREEN_ROW 0x20
#define PSOPT_TILE_ROW   0x20
#define PSOPT_MODE_TILES         13
#define PSOPT_DIM_PALETTE_BITS   0x3000
#define PSOPT_TILE_MASK          0xfff
#define PSOPT_SCREEN_ROW_TILES   0x20

extern "C" {
extern void Mg_DrawSpriteListEntry(void *sprite, int x, int y, Matrix2x2 *matrix);

u16 sPsOptSoundPrevSprite[] = {0x00f8, 0x41f8, 0xd249, 0xffff};
u16 sPsOptSoundNextSprite[] = {0x00f8, 0x41f8, 0xd247, 0xffff};
extern int GetGameLanguage(void);
int GetSoundMode(void);
void SetSoundMode(int mode);
void TurnBacklightOn(void);
void TurnBacklightOff(void);
extern unsigned char gSubScreenLayers;
extern unsigned char gBacklightEnabled;
}
void PsOpt_PlaceIcon(dMgPsOpt_c::TouchIcon_c *icon, int style, int variant, short x, short y);

struct PsOptHalfSize {
    PsOptHalfSize(short w, short h) : mHalfW(w), mHalfH(h) {}
    ~PsOptHalfSize();

    short mHalfW;
    short mHalfH;
};

PsOptHalfSize sPsOptIconPosA[5] = {
    PsOptHalfSize(0x20, 0x10), PsOptHalfSize(0x20, 0x10), PsOptHalfSize(0x18, 0x10),
    PsOptHalfSize(0x1c, 0x10), PsOptHalfSize(0x1c, 0x10),
};
PsOptHalfSize sPsOptIconPosB[5] = {
    PsOptHalfSize(0x30, 0x10), PsOptHalfSize(0x18, 0x10), PsOptHalfSize(0x30, 0x10),
    PsOptHalfSize(0x30, 0x10), PsOptHalfSize(0x30, 0x10),
};
PsOptHalfSize sPsOptStylePos[7] = {
    PsOptHalfSize(0x3c, 0x10), PsOptHalfSize(0x1c, 0x10), PsOptHalfSize(0x08, 0x10),
    PsOptHalfSize(0x08, 0x10), PsOptHalfSize(0x18, 0x10), PsOptHalfSize(0x28, 0x10),
    PsOptHalfSize(0x20, 0x10),
};

dMgPsOpt_c::TouchIcon_c::TouchIcon_c() {}

dMgPsOpt_c::dMgPsOpt_c() {
    PsOpt_PlaceIcon(&mIcons[kIconSoundMode], kStyleSoundMode, GetSoundMode(), PSOPT_SOUND_MODE_X, PSOPT_SOUND_ROW_Y);
    PsOpt_PlaceIcon(&mIcons[kIconSoundPrev], kStyleSoundPrev, 0, PSOPT_SOUND_PREV_X, PSOPT_SOUND_ROW_Y);
    PsOpt_PlaceIcon(&mIcons[kIconSoundNext], kStyleSoundNext, 0, PSOPT_SOUND_NEXT_X, PSOPT_SOUND_ROW_Y);
    PsOpt_PlaceIcon(&mIcons[kIconSoundLabel], kStyleSoundLabel, 0,
                    sPsOptIconPosA[GetGameLanguage()].mHalfW + PSOPT_LABEL_X, PSOPT_SOUND_ROW_Y);
    PsOpt_PlaceIcon(&mIcons[kIconLightOn], kStyleLight, 0, PSOPT_LIGHT_ON_X, PSOPT_LIGHT_ROW_Y);
    PsOpt_PlaceIcon(&mIcons[kIconLightOff], kStyleLight, 0, PSOPT_LIGHT_OFF_X, PSOPT_LIGHT_ROW_Y);
    PsOpt_PlaceIcon(&mIcons[kIconLightLabel], kStyleLightLabel, 0,
                    sPsOptIconPosB[GetGameLanguage()].mHalfW + PSOPT_LABEL_X, PSOPT_LIGHT_ROW_Y);
    PsOpt_PlaceIcon(&mIcons[kIconBack], kStyleBack, 0, PSOPT_BACK_X, PSOPT_BACK_Y);

    mIconCount = kIconCount;
    mIconCount = 0;
    mActive = kPanelShut;
}

dMgPsOpt_c::~dMgPsOpt_c() {}

dMgPsOpt_c::TouchIcon_c::~TouchIcon_c() {}

void dMgPsOpt_c::Open() {
    mIcons[kIconSoundMode].mOn = 1;
    if (gBacklightEnabled != 0) {
        mIcons[kIconLightOn].mOn = 1;
        mIcons[kIconLightOff].mOn = 0;
    } else {
        mIcons[kIconLightOn].mOn = 0;
        mIcons[kIconLightOff].mOn = 1;
    }
    mIcons[kIconBack].mOn = 0;
    gSubScreenLayers |= kSubBgBit;
    mIconCount = kIconCount;
    mActive = kPanelOpen;
}

void dMgPsOpt_c::Close() {
    gSubScreenLayers &= ~kSubBgBit;
    mIconCount = 0;
    mActive = kPanelShut;
}

u8 dMgPsOpt_c::Update() {
    u8 state = mActive;

    switch (state) {
    case kPanelOpen:
        if (mIcons[kIconBack].TouchArea_Update(-1)) {
            mIcons[kIconBack].Press();
            mCloseTimer = PSOPT_CLOSE_FRAMES;
            mActive = kPanelClosing;
            Sound_PlayBank2_2D(kSndBack);
        } else {
            if (mIcons[kIconSoundMode].mReady != 0) {
                int changed = 0;
                int mode = GetSoundMode();

                if (mIcons[kIconSoundMode].TouchArea_Update(-1) ||
                    mIcons[kIconSoundNext].TouchArea_Update(-1) ||
                    mIcons[kIconSoundLabel].TouchArea_Update(-1)) {
                    if (mode == PSOPT_LAST_SOUND_MODE)
                        mode = 0;
                    else
                        mode = (mode + 1) & 0xff;
                    mIcons[kIconSoundNext].mOn = 0;
                    mIcons[kIconSoundNext].Press();
                    changed = 1;
                } else if (mIcons[kIconSoundPrev].TouchArea_Update(-1)) {
                    if (mode == 0)
                        mode = PSOPT_LAST_SOUND_MODE;
                    else
                        mode = (mode - 1) & 0xff;
                    mIcons[kIconSoundPrev].mOn = 0;
                    mIcons[kIconSoundPrev].Press();
                    changed = 1;
                }

                if (changed != 0) {
                    SetSoundMode(mode);
                    mIcons[kIconSoundMode].mVariant = mode;
                    mIcons[kIconSoundMode].Select();
                    Sound_PlayBank2_2D(kSndMode);
                }
            }

            if (mIcons[kIconLightOn].mReady != 0 && mIcons[kIconLightOff].mReady != 0) {
                int dir = 0;

                if (mIcons[kIconLightOn].TouchArea_Update(-1)) {
                    dir = -1;
                } else if (mIcons[kIconLightOff].TouchArea_Update(-1)) {
                    dir = 1;
                } else if (mIcons[kIconLightLabel].TouchArea_Update(-1)) {
                    dir = (mIcons[kIconLightOn].mOn != 0) ? 1 : -1;
                }

                if (dir < 0) {
                    if (mIcons[kIconLightOn].mOn != 0) {
                        Sound_PlayBank2_2D(kSndReject);
                    } else {
                        TurnBacklightOn();
                        Sound_PlayBank2_2D(kSndLight);
                    }
                    mIcons[kIconLightOn].Select();
                    mIcons[kIconLightOff].mOn = 0;
                } else if (dir > 0) {
                    if (mIcons[kIconLightOff].mOn != 0) {
                        Sound_PlayBank2_2D(kSndReject);
                    } else {
                        TurnBacklightOff();
                        Sound_PlayBank2_2D(kSndLight);
                    }
                    mIcons[kIconLightOn].mOn = 0;
                    mIcons[kIconLightOff].Select();
                }
            }
        }
        break;

    case kPanelClosing:
        if (DecIfAbove0_Byte(&mCloseTimer) == 0)
            Close();
        break;
    }

    for (int i = 0; i < mIconCount; i++)
        mIcons[i].Behavior();

    return mActive;
}

int dMgPsOpt_c::Draw() {
    int i;

    if (mActive == kPanelShut)
        return 0;

    for (i = 0; i < mIconCount; i++) {
        mIcons[i].Render();
    }

    return 1;
}

int dMgPsOpt_c::IsIdle() {
    int i;

    for (i = 0; i < mIconCount; i++) {
        if (mIcons[i].mPressTimer != 0)
            return 0;
    }

    return 1;
}

void PsOpt_PlaceIcon(dMgPsOpt_c::TouchIcon_c *icon, int style, int variant, short x, short y) {
    int kind;
    int lang, lang2;

    icon->mStyle = style;
    kind = (style < kStyleBack) ? 2 : 1;
    icon->mVariant = variant;

    if (style == kStyleSoundLabel) {
        lang = GetGameLanguage();
        lang2 = GetGameLanguage();
        icon->Place(kind, x, y, sPsOptIconPosA[lang].mHalfW, sPsOptIconPosA[lang2].mHalfH);
    } else if (style == kStyleLightLabel) {
        lang = GetGameLanguage();
        lang2 = GetGameLanguage();
        icon->Place(kind, x, y, sPsOptIconPosB[lang].mHalfW, sPsOptIconPosB[lang2].mHalfH);
    } else {
        icon->Place(kind, x, y, sPsOptStylePos[style].mHalfW, sPsOptStylePos[style].mHalfH);
    }
}

void dMgPsOpt_c::TouchIcon_c::Render() {
    volatile s16 xy[2];
    void *sprites;
    u16 *scr;
    u16 tile;
    int i;
    int w;
    int mask;
    int row;
    int col;
    int y;
    int h;
    int x;

    xy[0] = mX;
    xy[1] = mY;

    switch (mStyle) {
    case kStyleSoundPrev:
        if (mOn != 0)
            xy[0] = (xy[0] - PSOPT_PRESS_SHIFT);
        sprites = sPsOptSoundPrevSprite;
        break;

    case kStyleSoundNext:
        if (mOn != 0)
            xy[0] = (xy[0] + PSOPT_PRESS_SHIFT);
        sprites = sPsOptSoundNextSprite;
        break;

    case kStyleSoundMode:
        scr = (u16 *)((char *)G2S_GetBG1ScrPtr() + PSOPT_MODE_SCREEN_OFFSET);
        tile = ((mVariant << 6) + PSOPT_MODE_FIRST_TILE);
        for (i = 0; i < PSOPT_MODE_TILES; i++) {
            scr[0] = tile;
            scr[PSOPT_SCREEN_ROW] = (tile + PSOPT_TILE_ROW);
            scr++;
            tile++;
        }
    case kStyleLight:
    case kStyleBack:
        mask = (mOn != 0) ? 0 : PSOPT_DIM_PALETTE_BITS;
        w = mHalfW;
        scr = (u16 *)G2S_GetBG1ScrPtr();
        x = mX;
        h = mHalfH;
        x -= w;
        x >>= 3;
        scr += x;
        y = mY;
        y -= h;
        scr += (y >> 3) << 5;
        for (row = 0; row < mHalfH >> 2; row++) {
            for (col = 0; col < w >> 2; col++) {
                scr[col] = (mask | (scr[col] & PSOPT_TILE_MASK));
                w = mHalfW;
            }
            scr += PSOPT_SCREEN_ROW_TILES;
        }
        return;

    default:
        return;
    }

    Mg_DrawSpriteListEntry(sprites, xy[0], xy[1], 0);
}
