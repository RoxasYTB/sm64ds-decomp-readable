//cpp
/* dMgPsOpt_c -- the minigame pause and options touch panel, ov004.
 *
 * Eight buttons on the touch screen. Top row is the sound mode (previous,
 * the mode graphic, next, and a language-sized caption). Middle row is the
 * backlight (on, off, and its caption). The bottom button closes the panel.
 * mActive is 1 while it takes touches, 2 while the close delay runs, 0 when
 * shut. dScMgBase_c owns the one instance, mTouchOptions.
 */
// (the member call grows it 0x284 to 0x298 and retargets the callees).
// PsOpt_PlaceIcon calls GetGameLanguage() twice per caption (one call shrinks
// it 0x120 to 0x108). TouchIcon_c::Render keeps the volatile s16 xy pair
// and the mHalfW reload (plain spellings shrink it 0x1a8 to 0x198/0x1a4).
// The ctor keeps the store of 8 before the store of 0 (dropping it shrinks
// it 0x16c to 0x164).

#include "types.h"
#include "dMgPsOpt_c.h"
#include "Sound.h"
#include "nitro/gx/gx_bgcnt.h"
#include "math/CalcLib.h"
#include "sound_data.h"

/* The blitter's 2x2 matrix. This panel always passes none. */
struct Matrix2x2;

/* dThIcon_c keeps these two generic. The other derived icons do not agree
   on names, so the names stay in this file.
     mParamA mStyle                  which graphic
     mParamB mVariant                sound mode, or 0 */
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

/* 0x64 mode changed, 0x65 back, 0x66 backlight changed, 0x67 rejected. */
enum { kSndMode = 0x64, kSndBack = 0x65, kSndLight = 0x66, kSndReject = 0x67 };

/* Sub-screen BG enable shadow. Value 2 is this panel. */
enum { kSubBgBit = 2 };
#define PSOPT_SOUND_ROW_Y        0x38 /* y of the sound row icons, px */
#define PSOPT_SOUND_MODE_X       0xac
#define PSOPT_SOUND_PREV_X       0x64
#define PSOPT_SOUND_NEXT_X       0xf4
#define PSOPT_LIGHT_ROW_Y        0x68 /* y of the light row icons, px */
#define PSOPT_LIGHT_ON_X         0x8c
#define PSOPT_LIGHT_OFF_X        0xcc
#define PSOPT_LABEL_X            0x18 /* a row's label sits this far right of its half width */
#define PSOPT_BACK_X             0x80
#define PSOPT_BACK_Y             0xa8
#define PSOPT_CLOSE_FRAMES       20
#define PSOPT_LAST_SOUND_MODE    2    /* sound modes 0..2 */
#define PSOPT_PRESS_SHIFT        2    /* a pressed arrow moves 2 px towards its direction */
#define PSOPT_MODE_SCREEN_OFFSET 0x19e /* byte offset in the BG1 screen of the mode caption (tile row 6, column 15) */
#define PSOPT_MODE_FIRST_TILE    0x13
#define PSOPT_SCREEN_ROW 0x20 /* u16 entries per 256px-wide screen row */
#define PSOPT_TILE_ROW   0x20 /* tile numbers per row of the 4-bit tile sheet */
#define PSOPT_MODE_TILES         13
#define PSOPT_DIM_PALETTE_BITS   0x3000 /* screen-entry palette bits of a dimmed icon */
#define PSOPT_TILE_MASK          0xfff
#define PSOPT_SCREEN_ROW_TILES   0x20

extern "C" {
extern void Mg_DrawSpriteListEntry(void *sprite, int x, int y, Matrix2x2 *matrix);
/* The two arrow sprites: one 16x16 OAM entry each (tile 0x49 previous,
   0x47 next, palette 13) and a 0xffff terminator. Mg_DrawSpriteListEntry
   copies the entry and draws it. */
u16 sPsOptSoundPrevSprite[] = {0x00f8, 0x41f8, 0xd249, 0xffff};
u16 sPsOptSoundNextSprite[] = {0x00f8, 0x41f8, 0xd247, 0xffff};
extern int GetGameLanguage(void);
/* Writes the icon center, half extents, touch kind, and clears the blink. */
/* Toggles mOn, drops mReady, and reloads mPressTimer from mPressTime. */
/* Sound::Play2D(NCS_SEQARC_SYSTEM, id). The ROM calls this thunk, not Play2D. */
int GetSoundMode(void);
void SetSoundMode(int mode);
void TurnBacklightOn(void);
void TurnBacklightOff(void);
/* Sub BG enable bits. dScMgBase_c saves them in mSavedSubBgBits. */
extern unsigned char gSubScreenLayers;
/* 1 while the backlight is on. TurnBacklightOn / Off write it. */
extern unsigned char gBacklightEnabled;
}
void PsOpt_PlaceIcon(dMgPsOpt_c::TouchIcon_c *icon, int style, int variant, short x, short y);

/* One icon's half extents. The destructor is the shared empty arm9 one, so it is declared here and not defined. */
struct PsOptHalfSize {
    PsOptHalfSize(short w, short h) : mHalfW(w), mHalfH(h) {}
    ~PsOptHalfSize();

    short mHalfW;
    short mHalfH;
};

/* Half extents per language: the sound-mode caption (sPsOptIconPosA), the
   backlight caption (sPsOptIconPosB), and per style for every other icon
   (sPsOptStylePos). mwcc builds and registers each element in this file's
   static initializer. */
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

    /* The ROM stores the full count and then clears it. Both stores stay. */
    mIconCount = kIconCount;
    mIconCount = 0;
    mActive = kPanelShut;
}

dMgPsOpt_c::~dMgPsOpt_c() {}

dMgPsOpt_c::TouchIcon_c::~TouchIcon_c() {}

/* Open. Lights the current sound and backlight choices and sets sub BG
   value 2. Called from the pause menu (Mg_UpdateMenu). */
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

/* Shut. Clears sub BG value 2. The close delay calls this, and so does
   dScMgBase_c::CloseMenu. */
void dMgPsOpt_c::Close() {

    gSubScreenLayers &= ~kSubBgBit;
    mIconCount = 0;
    mActive = kPanelShut;
}

/* One frame of input. Returns mActive; the pause menu
   (Mg_UpdateMenu) yields the frame while that is nonzero. */
u8 dMgPsOpt_c::Update() {
    u8 state = mActive;

    switch (state) {
    case kPanelOpen:
        if (mIcons[kIconBack].TouchArea_Update(-1)) {
            /* Back: pulse the button, then let state 2 run the delay down. */
            mIcons[kIconBack].Press();
            mCloseTimer = PSOPT_CLOSE_FRAMES;
            mActive = kPanelClosing;
            Sound_PlayBank2_2D(kSndBack);
        } else {
            if (mIcons[kIconSoundMode].mReady != 0) {
                /* Sound mode wraps 0, 1, 2. Next, the mode graphic, and the
                   caption step forward; previous steps back. */
                int changed = 0;
                int mode = GetSoundMode();

                if (mIcons[kIconSoundMode].TouchArea_Update(-1) ||
                    mIcons[kIconSoundNext].TouchArea_Update(-1) ||
                    mIcons[kIconSoundLabel].TouchArea_Update(-1)) {
                    if (mode == PSOPT_LAST_SOUND_MODE)
                        mode = 0;
                    else
                        mode = (mode + 1) & 0xff; /* u8 wrap */
                    mIcons[kIconSoundNext].mOn = 0;
                    mIcons[kIconSoundNext].Press();
                    changed = 1;
                } else if (mIcons[kIconSoundPrev].TouchArea_Update(-1)) {
                    if (mode == 0)
                        mode = PSOPT_LAST_SOUND_MODE;
                    else
                        mode = (mode - 1) & 0xff; /* u8 wrap */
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
                /* On turns the backlight on, off turns it off, the caption toggles. */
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

/* Draw every live icon. Returns 1 while the panel is up, which makes
   dScMgBase_c::DrawMenu skip the rest of the touch-screen UI. */
int dMgPsOpt_c::Draw() {
    int i;

    if (mActive == kPanelShut)
        return 0;

    for (i = 0; i < mIconCount; i++) {
        mIcons[i].Render();
    }

    return 1;
}

/* 1 when no live icon is still counting down a press. BeforeBehavior uses
   that as the gate before CloseMenu closes the panel. */
int dMgPsOpt_c::IsIdle() {
    int i;

    for (i = 0; i < mIconCount; i++) {
        if (mIcons[i].mPressTimer != 0)
            return 0;
    }

    return 1;
}

/* Place one icon. Styles below the back button are an edge-triggered hit
   (kind 2); the back button is a held hit (kind 1). TouchArea_Update is
   what reads that kind. The two captions take their half extents from the
   per-language records; every other style shares the flat table. */
void PsOpt_PlaceIcon(dMgPsOpt_c::TouchIcon_c *icon, int style, int variant, short x, short y) {
    int kind;
    int lang, lang2;

    icon->mStyle = style;
    kind = (style < kStyleBack) ? 2 : 1; /* icon kind index: 2 for the sound and light group, 1 for Back */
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

/* Styles 2 and 3 draw an OAM arrow and nudge it two pixels while held.
   Styles 0, 1 and 6 repaint BG1 screen entries: style 0 first stamps a
   fresh 13-wide run for the current sound mode, then all three of them
   set or clear the palette bits over the icon's rectangle. The captions
   (styles 4 and 5) draw nothing of their own. */
void dMgPsOpt_c::TouchIcon_c::Render() {
    /* Kept (#821 r79): a local anonymous { s16 x, y; } and a brace-initialised s16 xy[2] are
       0x198 against 0x1a8. */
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
        /* fallthrough */
    case kStyleLight:
    case kStyleBack:
        /* Lit keeps palette 0. Dim sets screen-entry bits 0x3000. */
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
