//cpp
/**
 * Course-entry / results scene.
 *
 * ov075 hosts ENTRY(6) and RESULT(7); both spawn dScEntry_c. Nested
 * icon_c (nine dThIcon_c leaves) and graphCallback_c (dGraph_c::callback_c
 * leaf). GraphCallback2 writes the sub BG2 screen base, decompresses the screen,
 * then steps every live icon through Render. icon_c::Behavior bobs the
 * selected character; icon_c::Render draws course, arrow and character
 * OAM.
 *
 * dScEntry_c_classInit_ENTRY / RESULT are reconstructed (RTTI dScEntry_c,
 * ENTRY/RESULT registry). Retail does not store those spellings. RESULT
 * is in d_s_entry_methods.cpp, this unit's upper part past the hole.
 * ENTRY (d_s_entry_entry.cpp) opens the next unit.
 *
 * deslop
 * The helpers are members with coined names: icon_c::Place, the three
 *   graphCallback_c setters, RenderIcons, SetSlotBorderPalette and
 *   RenderPlayerScores. The cartridge keeps none of their spellings.
 * Leftover: Link_IsNotHost is still the arm9 vs/region gate
 *   (MB_IsMultiBootChild, else gLinkLocalPlayerId). This TU's icon_c::Render
 *   case 13. Naming belongs in arm9.
 * Leftover: ApproachLinear2 stays mangled. No header. This TU's
 *   icon_c::Behavior.
 * Leftover: sChoiceIconSprites / sLeftArrowSprite / sRightArrowSprite / sCharacterIconSprites are
 *   OAM. sSoundCaptionHalfExtentsByLanguage, sBacklightCaptionHalfExtentsByLanguage,
 *   sCenterButtonHalfExtentsByLanguage and sIconHalfExtents (each with a second,
 *   unnamed label inside it) are language- or type-indexed
 *   width/height pairs (4-byte stride). Their BSS remains external. The
 *   sprite templates and pointer lists now have native definitions below;
 *   original artwork names are still unknown.
 * Leftover: gVsCourseIndex is still the linker name of the selected
 *   character. This TU's icon_c::Behavior. Naming belongs in arm9.
 * Leftover: g_profile_ENTRY / g_profile_RESULT live outside this TU
 *   (S14). leftover return new belongs with the factories.
 *
 * Source order IS the ROM's: `#pragma defer_codegen off` below makes
 * mwccarm emit .text in source order instead of reverse. Do not reorder.
 * Under deferred codegen the out-of-line destructor emitted D0 before D1,
 * which is why the pair used to stay in its own files. Written first in
 * this ascending file, it emits D1, D0, D2 -- the cartridge's order --
 * and the unreferenced D2 is dropped at link. The destructor is the key
 * function, so this file also emits the vtable and the typeinfo chain;
 * its own and nested-class metadata now use complete native data ranges;
 * ancestor copies retain their separately configured homes.
 *
 * The unit goes on past this file.
 * 37 separately owned functions still sit in the hole after it,
 * each its own file. d_s_entry_methods.cpp now owns the rest
 * (the player-select and sync steps, the helpers through
 * SetSteps, the six scene methods, the RESULT factory and the
 * OamAnimation and icon_c constructors). A licensed range cannot step
 * over the remaining helpers. The code past the ENTRY factory is
 * dEntObj_c, not this class.
 */

#pragma defer_codegen off

#include "dScEntry_c.h"
#include "Sublevel.h"
#include "OAM.h"
#include "OamAttr.h"
#include "nitro/gx/gx_bgcnt.h"
#include "nitro/hw/registers.h"
#include "math/Approach.h"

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


/* Written first so D1 and D0 are emitted first, as in the cartridge. The
 * body is empty: tearing down the four OamAnimations and the nine icon_c
 * leaves in reverse declaration order, then chaining to dScene_c, is all
 * compiler-generated. */
dScEntry_c::~dScEntry_c() {}

/* The deleting destructor (D0) has no source of its own: the compiler emits
   it from the definition above. */

dScEntry_c::icon_c::~icon_c() {}

OamAnimation::~OamAnimation() {}

void dScEntry_c::icon_c::Render() {
    /* Kept (#821 r21). The ROM stores mX/mY to the stack and reads them back
       at each OAM call. A plain s16[2] or two s16 locals stay in registers
       (0x248 against 0x250); a Vector3s is 7 words off (wrong frame slots).
       A local four-byte { s16 x, y; } with an empty inline destructor
       matches exactly, as any non-POD aggregate would, but nothing in the
       ROM names such a type, so it would only trade one launder for
       another. dMgPsOpt_c's twin Render has the same pair. */
    /* Kept (#821 r79): a local anonymous { s16 x, y; } and a brace-initialised s16 xy[2] are
       0x248. */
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
                spriteIndex += ENTRY_NUM_VS_COURSES; /* the second set of icons: ready courses */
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
        /* Cases 0..2 share the fill loop with cases 8..11. */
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

/* A course icon (type 13) slides up while its course is picked and down otherwise,
 * taking the new pick once out of sight. */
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

/* Coined: sets an icon's type and index, then places its touch area. Types
 * below 7 fire when the pen enters, 7..12 on a new touch, 13 never. Types
 * 5, 6 and 11 are captions whose half extents depend on the language; the
 * rest share one table indexed by type. dMgPsOpt_c's PsOpt_PlaceIcon is the
 * same routine for the minigame options panel. */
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

/* Ties the callback to scene and its BG2 screen base. */
void dScEntry_c::graphCallback_c::Init(dScEntry_c *scene, int screenBase) {
    entryScene = scene;
    bg2ScreenBase = screenBase;
}

/* Sets the bottom screen's BG2 screen base. */
void dScEntry_c::graphCallback_c::SetBg2ScreenBase(int screenBase) {
    bg2ScreenBase = screenBase;
}

/* GraphCallback2 decompresses the queued screen into BG2 at the next VBlank
   and frees it. A screen queued before that keeps its place. */
void dScEntry_c::graphCallback_c::QueueBg2Screen(void *screen) {
    if (compressedBg2Screen == 0)
        compressedBg2Screen = screen;
}

/* On the graph's second stage: sets the BG2 screen base, unpacks a queued BG2 screen
 * and draws the scene's icons. */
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

/* Coined: GraphCallback2 calls it in VBlank to draw every live icon. */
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

/* recovered: dScEntry_c recolours the border of one VS/wireless entry-menu slot box.
 *
 * G2_GetBG1ScrPtr gives the BG1 screen map and Session_GetSlotOfRank maps the slot index to
 * the entry's palette row. The box for `slot` starts at row 4 + 2n, column 4, with a
 * row pitch of 5 + n rows, where n = 4 - gSessionPlayerCount (the player count), so the
 * entry offset is slot * (32n + 0xa0) + (64n + 0x84).
 *
 * The border is written as four single entries - the left and right columns of rows 1
 * and 2 - followed by a 24-wide sweep over rows 0 and 3, which also covers the corners.
 * Each write replaces the 4-bit palette field (bits 12..15) of the map entry and leaves
 * the tile number and flip bits alone. `dim` selects the palette four rows earlier,
 * which is how an inactive slot is drawn.
 *
 * The palette is a u16 and the field is spelled `(u16)(pal << 12)`: mwccarm narrows
 * that as `lsl #0x1c` in place on the palette's own register, then `lsr #16` folded
 * into each `orr`, with the loop's copy hoisted - exactly the ROM's register use.
 * Spelling the shift through separate named temporaries gives the same schedule but
 * a rotated register assignment.
 */

extern "C" {

int Session_GetSlotOfRank(int val);
}
extern u8 gSessionPlayerCount;

static inline void SetPalette(u16 *entry, u16 pal) {
    *entry = (*entry & ENTRY_SCR_NO_PALETTE) | (u16)(pal << 12);
}

/* Paints the border of player slot slot in its station's palette, dimmer when dim. */
void dScEntry_c::SetSlotBorderPalette(int slot, int dim) {
    int players = gSessionPlayerCount;
    u16 *map = (u16 *)G2_GetBG1ScrPtr();
    u16 pal = Session_GetSlotOfRank(slot) + ENTRY_PLAYER_PLTT_BASE;
    u16 *p;
    int i;
    int n = ENTRY_MAX_PLAYERS - players;
    int offset = slot * (n * 0x20 + 0xa0) + (n * 0x40 + 0x84); // slot pitch and first slot offset, in map entries; both grow for fewer players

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

/* recovered: dScEntry_c draws the per-player rows of the VS/wireless entry menu.
 *
 * One row per joined player (gSessionPlayerCount of them). With d = 4 - players, the rows
 * start at x = sScoreRowStartX[d] and step by 16d + 0x38, which is how the layout
 * spreads two players wider apart than four.
 *
 * Each row emits three things through OAM::Render: the player icon at y = 0x98, the
 * character-index sprite at x + 0x1c, and a three-digit score at y = 0xb0. The score is
 * the shared base at gDebugSettings+0x1d4 plus this player's delta from gNumCoins,
 * split by / 100, / 10 and % 10. Leading zeros are suppressed and the pen advances by 8
 * for a drawn digit and 4 for a skipped one, so the number stays centred. Where a call
 * returns an OAM attribute block, the low ten bits of the second word are the tile
 * index, and the digit or character index is ADDED to it rather than stored - that is
 * the `(val & ~0x3ff) | ((n + (val << 22 >> 22)) & 0x3ff)` in each block.
 *
 * Two spellings carry the register assignment and are load-bearing:
 *   - `rem` (the n % 100 remainder) is declared INSIDE the digit block, after `dx`.
 *     Giving that web a name and that rank is what hands the strength-reduced row
 *     offset r7 and the remainder r8; with the remainder anonymous the two swap, and
 *     with `rem` declared in any outer scope it lands in sb instead.
 *   - in the LAST digit block only, the attribute field is added as
 *     `(val << 22 >> 22) + digit`, not `digit + (val << 22 >> 22)`. The three earlier
 *     blocks read their digit from a value that is already in hand, so either order
 *     colours the same; here the digit is divided out at the point of use and the
 *     operand order decides which of r0/r1 holds the shifted attribute word.
 */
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

/* Draws every player's icon and score below the figures. */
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

/* Sprite-template lists reached through the Entry animation tables.
 * Both entries are drawn; attr3 == 0xffff ends the list after its last sprite.
 * Original list identifiers and artwork roles remain unproven. */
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

/* Templates consumed by the four choice icons, selected-character icon and
 * player-result rows. The final entry is drawn before attr3 terminates each
 * list. Numeric identities are retained where artwork roles are unproven.
 * The eight-pointer list has four base choices plus four alternate choices;
 * the five-pointer list includes the initial selection at index 4. */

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
/* Width/height pairs and the step sets __sinit installs. One Pair type, so
   every pair registers the same empty destructor. Groups of five are what
   makes the language stores schedule like the ROM. Definition order is the
   static-init order. */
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

/* Left x of the first player row, indexed by 4 - players. */
extern "C" u8 sScoreRowStartX[4] = {0x20, 0x2c, 0x48, 0x00};

/* Course id started for each VS course slot. */
extern "C" s8 sVsCourseSublevels[4] = {SUBLEVEL_VS_MAIN, SUBLEVEL_VS_ISLAND, SUBLEVEL_PEACH_SLIDER,
                                        SUBLEVEL_VS_CROSS};

/* X the language tag is drawn at, indexed by language. Read-only, so the
   compiler files it in .rodata where the cartridge keeps it. */
extern "C" const s16 sLeftButtonXByLanguage[6] = {0x56, 0x56, 0x4e, 0x56, 0x46, 0x00};
