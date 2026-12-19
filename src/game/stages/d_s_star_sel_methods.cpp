//cpp
/* leftovers:
 * - defer_codegen off stays, and the file stays in ROM order.
 *   Reordering moves the run.
 * - The destructor is written so D1 lands below D0.
 * The extra D2 is unreferenced and dropped at link.
 *   It is the key function, so this file emits the vtable. The
 *   native vtable, typeinfo and profile now own their complete data range.
 * - common.h stays before dScStarSel_c.h. The other order grows
 *   Render by 0x18 bytes.
 * - The seven helpers carry coined names (GetCharacterSlot through
 *   UpdateCharacterSelect). Every caller is in this class, and the
 *   bodies only touch this object's fields.
 * - gPadData is PadData[], so the 4-byte record stride is in the
 *   type. A flat u16[i*2] form costs UpdateCharacterSelect seventeen words.
 *
 * dScStarSel_c, the star-select screen. ov003 code. Base is dScene_c.
 */
#pragma defer_codegen off
#include "common.h"
#include "ProfileId.h"
#include "nitro/os/ownerInfo.h"
#include "Sublevel.h"
#include "PlayerInput.h"
#include "nitro/hw/registers.h"
#include "SpawnInfo.h"
#include "dScStarSel_c.h"
#include "decl_common.h"
#include "nitro/fx/fx.h"

/* Eye, focus, and up for G3i_LookAt_. 20.12 fixed-point.
   extern keeps the retail global binding; a plain const would be local.
   The first two are declared out of address order: mwcc emits that pair reversed. */
extern const VecFx32 sStarSelectCameraUp = {0, 0x1000, 0};
extern const VecFx32 sStarSelectCameraPos = {0, 0, 0x00f60000};
extern const VecFx32 sStarSelectCameraTarget = {0, 0, 0};
#include "dFdBrightness_c.h"
#include "dFdColor_c.h"
#include "OAM.h"
#include "SaveData.h"
#include "Message.h"
#include "Sound.h"
#include "nitro/gx/gx_bgcnt.h"
#include "nitro/gx/gx.h"
#include "nitro/gx/gx_vramcnt.h"
#include "nitro/gx/gx_load.h"
#include "nitro/gx/g3x.h"
#include "nitro/gx/g3_util.h"
#include "GX.h"
#include "private/controller_input.h"
#include "math/MtxStack.h"
#include "nitro/fx/fx_trig.h"
#include "math/CalcLib.h"
#include "sound_data.h"
#include "nitro/pad/pad_keys.h"
#include "ArchiveIds.h"

/* dScStarSel_c::mCharacter: the PLAYER_CHAR_* order of daPly_c.h, whose enum
   this unit does not include. */
#define SEL_CHAR_MARIO 0
#define SEL_CHAR_LUIGI 1
#define SEL_CHAR_WARIO 2
#define SEL_CHAR_YOSHI 3

/* mCursorTarget: what the pointer points at. */
#define STAR_SEL_CURSOR_PLATES 0
#define STAR_SEL_CURSOR_CHARS  1 /* the character strip */
#define STAR_SEL_CURSOR_FACE   2
/* mCursorShown. */
#define STAR_SEL_POINTER_HIDDEN 0
#define STAR_SEL_POINTER_WOKEN  1 /* by the d-pad */
#define STAR_SEL_POINTER_SHOWN  2
/* mAnimMode. */
#define STAR_SEL_ANIM_NONE      0
#define STAR_SEL_ANIM_FACE      1 /* the face was chosen */
#define STAR_SEL_ANIM_CHARACTER 2 /* a character was picked */
#define STAR_SEL_PICKED_FACE    3 /* mPickedChar after the face, past the SEL_CHAR_* */
#define STAR_SEL_PLATE_NONE     0xFF /* mSelectedPlate */
#define STAR_SEL_STRIP_FIXED_ORDER 4 /* mStripMode: sStarSelectCharacterOrder */
#define STAR_SEL_EXIT_DELAY_FRAMES   16 /* from a choice to the fade out */
#define STAR_SEL_REPEAT_FIRST_FRAMES 16 /* d-pad auto-repeat: after a press */
#define STAR_SEL_REPEAT_HELD_FRAMES  8  /* ... and while held */
#define STAR_SEL_BOUNCE_DELAY_FRAMES 120 /* between two bounces of the TOUCH ME! prompt */
#define STAR_SEL_NUM_STRIP_CHARS     3 /* Mario, Luigi and Wario on the character strip */
#define STAR_SEL_STRIP_MODE_ONE_CHAR 2 /* mStripMode - 2 is the strip's last index */
#define STAR_SEL_STRIP_MODE_TWO_CHARS 3
#define STAR_SEL_NUM_CHARACTERS      (SEL_CHAR_YOSHI + 1)
#define STAR_SEL_NUM_DIGITS          3
#define STAR_SEL_DIGIT_PALETTE       8 /* the palette the digit sprites use */
#define STAR_SEL_LAST_LEVEL_NUMBER   0xf
#define STAR_SEL_TWO_DIGIT_LEVEL     10
#define STAR_SEL_FOV_IDX             0xb /* FX_SinIdx index of the half field of view */
#define STAR_SEL_FACE_STEP_SHRINK    2 /* mFaceAnimStep: shrinks until the exit delay ends */
#define STAR_SEL_FACE_STEP_SPIN      3
#define STAR_SEL_BOUNCE_BELOW        2 /* mBouncePhase bit: below the rest line */
#define STAR_SEL_BOUNCE_BELOW_TURNED 3 /* below the line, velocity turned positive */
/* The language archives (en, fr, de, it, es) and the index of the palette in each. */
#define STAR_SEL_ARCHIVE_EN          0xA000
#define STAR_SEL_ARCHIVE_FR          0xA400
#define STAR_SEL_ARCHIVE_DE          0xA800
#define STAR_SEL_ARCHIVE_IT          0xAC00
#define STAR_SEL_ARCHIVE_ES          0xB000
#define STAR_SEL_PLTT_FILE_INDEX     0xA
#define STAR_SEL_DIGIT_WIDTH         9
#define STAR_SEL_PICKED_NONE         0xFF /* mPickedChar */
#define STAR_SEL_STARS_PER_COURSE    7
#define STAR_SEL_LAST_COURSE_LEVEL   0xE
#define STAR_SEL_SOUND_GROUP         3
/* Bottom screen layout, in pixels. */
#define STAR_SEL_FACE_X              128
#define STAR_SEL_FACE_Y              96
#define STAR_SEL_FACE_Y_LOW          136
#define STAR_SEL_COIN_ROW_Y          76
#define STAR_SEL_COIN_NUMBER_RIGHT_X 184
#define STAR_SEL_TIMES_DY            8 /* the 'x' sign sits this far below the digits' row */
#define STAR_SEL_ICON_DX             16
#define STAR_SEL_COUNTER_Y           172
#define STAR_SEL_BOWSER_COUNTER_Y    160 /* the counters sit higher on Bowser's levels */
#define STAR_SEL_STAR_NUMBER_RIGHT_X 244
#define STAR_SEL_STAR_NUMBER_RIGHT_X_BOWSER 184
#define STAR_SEL_LIFE_X              16
#define STAR_SEL_LIFE_X_BOWSER       80
#define STAR_SEL_LIFE_DIGITS_DX      24
#define STAR_SEL_LEVEL_NUM_X         124
#define STAR_SEL_LEVEL_NUM_X_TWO_DIGITS 119
#define STAR_SEL_LEVEL_NUM_Y         122
#define STAR_SEL_BOTTOM_BAR_Y        160
#define STAR_SEL_PLATE_PITCH         35
#define STAR_SEL_PLATE_X_EVEN        146
#define STAR_SEL_PLATE_MARK_Y        24
#define STAR_SEL_PLATE_NUMBER_Y      8
#define STAR_SEL_PLATE_POINTER_Y     6
#define STAR_SEL_CHAR_POINTER_DX     36
#define STAR_SEL_CHAR_POINTER_DY     8
#define STAR_SEL_FACE_POINTER_X      80
#define STAR_SEL_FACE_POINTER_DY     8
#define STAR_SEL_FACE_TOUCH_X        88
#define STAR_SEL_FACE_TOUCH_WIDTH    80
#define STAR_SEL_FACE_TOUCH_HALF_HEIGHT 40
#define STAR_SEL_FACE_TOUCH_HEIGHT   80
#define STAR_SEL_CHAR_TOUCH_HALF_WIDTH 24
#define STAR_SEL_CHAR_TOUCH_WIDTH    48
#define STAR_SEL_CHAR_TOUCH_HEIGHT   43
#define STAR_SEL_FACE_PRESS_FRAMES   6
#define STAR_SEL_PRESS_FRAMES        3
#define STAR_SEL_PRESS_DEPTH         3 /* a pressed character button sinks this many pixels */
#define STAR_SEL_PLATE_PITCH_3D      0x18000 /* the 3D plates are 24 units apart */
#define STAR_SEL_PULSE_MUL           10
#define STAR_SEL_BOUNCE_LAUNCH       0x400
#define STAR_SEL_BOUNCE_GRAVITY      0x100
#define STAR_SEL_BOUNCE_DAMPING      0x80
#define STAR_SEL_BOUNCE_STOP         0x180
#define STAR_SEL_FOG_SHIFT           2
#define STAR_SEL_BG0_PRIORITY        2
#define STAR_SEL_BG_SCROLL_Y         4
#define STAR_SEL_BG_PLTT_SIZE        0x1A0
#define STAR_SEL_SUB_BACKDROP_BYTES  2
#define STAR_SEL_OBJ_CHAR_OFFSET     0x2000
#define STAR_SEL_OBJ_LANG_PLTT_SIZE  0x120
#define STAR_SEL_OBJ_ICON_PLTT_SIZE  0xE0
#define STAR_SEL_SUB_OBJ_PLTT_SIZE   0x200
#define STAR_SEL_SUB_OBJ_CHAR_OFFSET 0x4000

/* The archive files this unit loads, named after their ROM file names. An id
 * is the archive (ar0 0x8000, en1 0x8400, c2d 0x9800, ar1 0x9c00, then one archive per
 * language from 0xa000: English, French, German, Italian, Spanish) plus the
 * file index inside it. */
enum StarSelFileId {
    FILE_OBJ_STAR_BMD = 0x8015,
    FILE_OBJ_STAR_KARA_BMD = 0x8017,
};

extern "C" {
extern unsigned char sStarSelectCharacterOrder[];
extern unsigned short sStarSelectDecimalDivisors[];

extern int gFrameStep;
extern PadData gPadData[];
void OamRender10_d_s_star_sel_methods(int, void *, int, int, int, int, int, int, int, int);
extern s8 gNextSublevel;
extern s32 gGlobalTimer;
extern u8 gPlayerCharacters[];
extern signed char gNumLives;
extern OamAttr gStarSelPlateMarkSelected;
extern OamAttr gStarSelPlateMarkUnselected;
extern OamAttr *gStarSelPlateNumbers[];
extern OamAttr *gStarSelCharSprites[];
extern OamAttr gStarSelBottomBarMainCourse[];
extern OamAttr gStarSelBottomBarSecretCourse[];
/* SaveData::IsCharacterUnlocked was declared three ways across the legacy
 * shards -- `int (unsigned int)`, the same with the parameter named, and
 * `u32 (u32)`. u32 IS unsigned int here, so the parameter type never
 * actually differed; only the return spelling did, and every call site in
 * this file consumes it as `!= 0`. The declaration in SaveData.h is the one
 * they all already held. */
}
extern unsigned char NumStars(void);
int IsStarCollectedInLevel(s8 levelID, s32 starID);

void CopyToViewMat(const Matrix4x3 *);

// vtable slot 16. Written first so D1 and D0 are
// emitted first, as in the cartridge. The body is empty: tearing down the
// dExtSimpleModel_c pair (__cxa_vec_cleanup) and the base destructors is all
// compiler-generated.
dScStarSel_c::~dScStarSel_c() {}

// vtable slot 17. The deleting destructor has no
// source of its own: mwccarm emits it from the definition above, directly
// after D1, ending with dScene_c's inline operator delete.

// The inverse of GetCursorCharacter: maps a
// character index to its strip slot, or 0 when it has none.
int dScStarSel_c::GetCharacterSlot(unsigned int chr) {
    unsigned char mode = mStripMode;
    if (mode == STAR_SEL_STRIP_FIXED_ORDER) {
        unsigned char *p = sStarSelectCharacterOrder;
        int i;
        for (i = 0; i < STAR_SEL_NUM_STRIP_CHARS; i++) {
            if (chr == *p) {
                return i;
            }
            p++;
        }
    } else if (mode >= STAR_SEL_STRIP_MODE_ONE_CHAR) {
        int slot = 0;
        int other;
        for (other = 0; other < STAR_SEL_NUM_STRIP_CHARS; other++) {
            if (SaveData::IsCharacterUnlocked(other) != 0) {
                if (other == chr) {
                    return slot;
                }
                slot++;
            }
        }
    }
    return 0;
}

// Maps the strip slot mCharCursor to a character
// index: through sStarSelectCharacterOrder when mStripMode is 4, otherwise the
// mCharCursor-th unlocked character when mStripMode is 2 or more; else 0.
int dScStarSel_c::GetCursorCharacter() {
    unsigned char mode = mStripMode;
    if (mode == STAR_SEL_STRIP_FIXED_ORDER) {
        return sStarSelectCharacterOrder[mCharCursor];
    }
    if (mode >= STAR_SEL_STRIP_MODE_ONE_CHAR) {
        int slot = 0;
        int chr = 0;
        for (; chr < STAR_SEL_NUM_STRIP_CHARS; chr++) {
            if (SaveData::IsCharacterUnlocked(chr) != 0) {
                if (slot == mCharCursor) {
                    return chr;
                }
                slot++;
            }
        }
    }
    return 0;
}

// Draws the coin record of the current level
// (SaveData::GetCoinRecord) as three digits drawn right to left, then the
// TIMES and COIN sprites.
void dScStarSel_c::RenderCoinScore() {
    int x = STAR_SEL_COIN_NUMBER_RIGHT_X;
    int lvl = SublevelToLevel(gNextSublevel);
    int coin = SaveData::GetCoinRecord(lvl);
    CalculateDigits(coin);
    int i;
    for (i = STAR_SEL_NUM_DIGITS - 1; i >= 0; i--) {
        signed char d = mDigits[i];
        if (d >= 0) {
            OAM::Render(0, OAM::NUMBERS[d], x, STAR_SEL_COIN_ROW_Y, STAR_SEL_DIGIT_PALETTE, -1, 0);
            x -= STAR_SEL_DIGIT_WIDTH;
        }
    }
    OAM::Render(0, &OAM::TIMES, x, STAR_SEL_COIN_ROW_Y + STAR_SEL_TIMES_DY, -1, -1, 0);
    OAM::Render(0, &OAM::COIN, x - STAR_SEL_ICON_DX, STAR_SEL_COIN_ROW_Y, -1, -1, 0);
}

// Draws the power-star count: NumStars() as three
// digits, drawn right to left, then the TIMES and POWER_STAR sprites.
void dScStarSel_c::RenderStarCount() {
    int x;
    int y;
    if (SublevelToLevel(gNextSublevel) >= COURSE_KOOPA1) {
        y = STAR_SEL_BOWSER_COUNTER_Y;
        x = STAR_SEL_STAR_NUMBER_RIGHT_X_BOWSER;
    } else {
        y = STAR_SEL_COUNTER_Y;
        x = STAR_SEL_STAR_NUMBER_RIGHT_X;
    }
    CalculateDigits(NumStars());
    {
        int i = STAR_SEL_NUM_DIGITS - 1;
        do {
            signed char d = mDigits[i];
            if (d >= 0) {
                OAM::Render(0, OAM::NUMBERS[d], x, y, STAR_SEL_DIGIT_PALETTE, -1, 0);
                x -= STAR_SEL_DIGIT_WIDTH;
            }
            i--;
        } while (i >= 0);
    }
    OAM::Render(0, &OAM::TIMES, x, y + STAR_SEL_TIMES_DY, -1, -1, 0);
    OAM::Render(0, &OAM::POWER_STAR, x - STAR_SEL_ICON_DX, y + STAR_SEL_TIMES_DY, -1, -1, 0);
}

// Splits value into three decimal digits in
// mDigits[0..2], dividing by sStarSelectDecimalDivisors[i] in turn; leading
// zeros are stored as -1 (blank) except the last digit.
void dScStarSel_c::CalculateDigits(int value) {
    int found = 0;
    int i;
    for (i = 0; i < STAR_SEL_NUM_DIGITS; i++) {
        unsigned short place = sStarSelectDecimalDivisors[i];
        int digit = value / place;
        if (digit == 0 && found == 0 && i != STAR_SEL_NUM_DIGITS - 1) {
            mDigits[i] = -1;
        } else {
            found = 1;
            mDigits[i] = digit;
        }
        value = (unsigned short)(value % place);
    }
}

// Draws the life counter: the LIFE_ICONS entry for
// mLifeIcon, the TIMES sprite, and the three digits of gNumLives.
void dScStarSel_c::RenderLifeCount() {
    int x;
    int y;
    if (SublevelToLevel(gNextSublevel) >= COURSE_KOOPA1) {
        y = STAR_SEL_BOWSER_COUNTER_Y;
        x = STAR_SEL_LIFE_X_BOWSER;
    } else {
        x = STAR_SEL_LIFE_X;
        y = STAR_SEL_COUNTER_Y;
    }
    OAM::Render(0, OAM::LIFE_ICONS[mLifeIcon], x, y + STAR_SEL_TIMES_DY, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
    OAM::Render(0, &OAM::TIMES, x + STAR_SEL_ICON_DX, y + STAR_SEL_TIMES_DY, -1, -1, 0);
    CalculateDigits((unsigned short)gNumLives);
    {
        int i = 0;
        x += STAR_SEL_LIFE_DIGITS_DX;
        do {
            signed char d = mDigits[i];
            if (d >= 0) {
                OAM::Render(0, OAM::NUMBERS[d], x, y, STAR_SEL_DIGIT_PALETTE, -1, 0);
                x += STAR_SEL_DIGIT_WIDTH;
            }
            i++;
        } while (i < STAR_SEL_NUM_DIGITS);
    }
}

// Per-frame selection handling: record hit
// tests and the D-pad.
//
// gActivePlayerSlot selects the active TouchInfo in gTouchInfo. If that record is
// held and its edge flag is set, its x and y are tested against a box around the face at
// (0x80, mFaceY); a hit sets mCursorTarget 2, mPickedChar 3, mAnimMode 1, seeds
// mPickPressTimer and mExitDelay and plays sound gSaveBlock.file.mCharacter + 0x3c.
//
// Failing that (and only with mStripMode above 1 and gSaveBlock.file.mCharacter == 3),
// the three characters are scanned in order: for each unlocked i, x and y
// of the same record are tested against mCharX/mCharY, and a hit sets
// mCursorTarget 1, mCharCursor to its strip slot, and mPickedChar, gPlayerCharacters
// and gStarSelectPickedCharacter to the character, mAnimMode 2, and plays the same sound.
//
// With no record active, the d-pad bits of gPadData[0].held move the
// selection: mCharRepeatTimer counts down, and while it is zero a held left/right
// steps mCharCursor within [0, mStripMode - 2] and reloads the timer with 0x10
// or 8 depending on the active player's pressed word.
//
// Codegen note: the stride belongs in the TYPE, and the INDEX is what gets named.
// Each gTouchInfo[idx] read refolds its own scale (`add r2, r4, r1, lsl #2`);
// flattening the records to a bare byte array with an explicit `* 4` costs 17
// words, and the same is true of the PadData records. The last
// six words were a register transposition between the `c + i` and record-row
// address temps, and what closed it was naming the INDEX (`int ri`) for the second
// record read instead of naming the row POINTER: a named row pointer welds both
// reads onto one address temp and inverts the r2/r3 assignment, while the named
// index leaves each read to fold its own scale and hands the row temp r2.
void dScStarSel_c::UpdateCharacterSelect() {
    int idx = gActivePlayerSlot;
    int valid = 0;
    int i;
    if (gTouchInfo[idx].held != 0) {
        valid = gTouchInfo[idx].edge != 0;
    }
    if (valid != 0) {
        if ((((unsigned char)(gTouchInfo[idx].x - STAR_SEL_FACE_TOUCH_X)) < STAR_SEL_FACE_TOUCH_WIDTH) &&
            (((unsigned char)((gTouchInfo[idx].y - mFaceY) + STAR_SEL_FACE_TOUCH_HALF_HEIGHT)) < STAR_SEL_FACE_TOUCH_HEIGHT)) {
            mCursorTarget = STAR_SEL_CURSOR_FACE;
            mPickedChar = STAR_SEL_PICKED_FACE;
            mPickPressTimer = (gFrameStep * STAR_SEL_FACE_PRESS_FRAMES);
            mAnimMode = STAR_SEL_ANIM_FACE;
            mExitDelay = STAR_SEL_EXIT_DELAY_FRAMES;
            Sound_PlayBank2_2D(gSaveBlock.file.mCharacter + NCS_SE_SYS_LETS_GO);
            return;
        }
        if (mStripMode <= 1) {
            return;
        }
        if (gSaveBlock.file.mCharacter != SEL_CHAR_YOSHI) {
            return;
        }
        for (i = 0; i < STAR_SEL_NUM_STRIP_CHARS; i++) {
            if (SaveData::IsCharacterUnlocked(i) != 0) {
                int ri = gActivePlayerSlot;
                if (((unsigned short)((gTouchInfo[gActivePlayerSlot].x - mCharX[i]) + STAR_SEL_CHAR_TOUCH_HALF_WIDTH)) < STAR_SEL_CHAR_TOUCH_WIDTH) {
                    if (((unsigned short)((gTouchInfo[ri].y - mCharY[i]) + STAR_SEL_CHAR_TOUCH_HALF_WIDTH)) < STAR_SEL_CHAR_TOUCH_HEIGHT) {
                        mCursorTarget = STAR_SEL_CURSOR_CHARS;
                        mCharCursor = GetCharacterSlot(i);
                        gPlayerCharacters[0] = i;
                        gStarSelectPickedCharacter = i;
                        mPickedChar = i;
                        mPickPressTimer = (gFrameStep * STAR_SEL_PRESS_FRAMES);
                        mAnimMode = STAR_SEL_ANIM_CHARACTER;
                        mExitDelay = STAR_SEL_EXIT_DELAY_FRAMES;
                        Sound_PlayBank2_2D(gSaveBlock.file.mCharacter + NCS_SE_SYS_LETS_GO);
                        return;
                    }
                }
            }
        }

        return;
    }
    if (gSaveBlock.file.controllerMode == CONTROLLER_MODE_STANDARD) {
        unsigned short ctrl = gPadData[0].held;
        if ((ctrl & (PAD_KEY_LEFT | PAD_KEY_RIGHT)) != 0) {
            unsigned short timer = mCharRepeatTimer;
            unsigned char next;
            if (timer != 0) {
                mCharRepeatTimer -= 1;
                return;
            }
            if (mCursorShown == STAR_SEL_POINTER_HIDDEN) {
                return;
            }
            if (mCursorTarget != STAR_SEL_CURSOR_CHARS) {
                return;
            }
            if (mStripMode < STAR_SEL_STRIP_MODE_TWO_CHARS) {
                return;
            }
            next = mCharCursor;
            if (ctrl & PAD_KEY_LEFT) {
                if (((gPadData[0].pressed & PAD_KEY_LEFT) != 0) || (timer == 0)) {
                    mCharRepeatTimer = (gPadData[idx].pressed & PAD_KEY_LEFT) ? (STAR_SEL_REPEAT_FIRST_FRAMES) : (STAR_SEL_REPEAT_HELD_FRAMES);
                    if (mCharCursor != 0) {
                        next = next - 1;
                    }
                }
            } else if (ctrl & PAD_KEY_RIGHT) {
                if (((gPadData[0].pressed & PAD_KEY_RIGHT) != 0) || (timer == 0)) {
                    mCharRepeatTimer = (gPadData[idx].pressed & PAD_KEY_RIGHT) ? (STAR_SEL_REPEAT_FIRST_FRAMES) : (STAR_SEL_REPEAT_HELD_FRAMES);
                    if (mCharCursor != (mStripMode - STAR_SEL_STRIP_MODE_ONE_CHAR)) {
                        next = next + 1;
                    }
                }
            }
            if (next == mCharCursor) {
                return;
            }
            mCharCursor = next;
            Sound_PlayBank2_2D(NCS_SE_COURSE_IN_STAR_CURSOR);
            return;
        }
    }

    mCharRepeatTimer = 0;
}

// vtable slot 12. Empty override.
void dScStarSel_c::OnPendingDestroy() {}

// vtable slot 9. Draws the whole screen: level
// number, the star plates, the character strip, the cursor and the bottom sprite.
//
// The two-digit level-number block was the last residue (13 words): the cartridge
// materialises the tens-digit x (mov r5,#0x77) right before the OAM::Render argument
// copy, and starts the /10 magic-multiply chain one instruction earlier. Writing the
// test in its POSITIVE sense -- `if (levelNum >= STAR_SEL_TWO_DIGIT_LEVEL) { render tens; numX += STAR_SEL_DIGIT_WIDTH; } else numX = 0x7c;`
// instead of `if (levelNum < 10) numX = 0x7c; else { ... }` -- puts the tens branch first in the
// linearisation and the whole 13-word argument-setup block falls into the cartridge's
// order. The two branches are otherwise identical, so this is a source-shape fact and
// not a code change.
s32 dScStarSel_c::Render() {
    s32 x;
    s32 i;
    s32 idx;
    dExtSimpleModel_c *plate;
    s32 pressY;
    Matrix4x3 mtx;

    RenderLifeCount();
    RenderStarCount();

    if (SublevelToLevel(gNextSublevel) < COURSE_KOOPA1) {
        u8 levelNum;
        s32 numX;
        RenderCoinScore();
        levelNum = SublevelToLevel(gNextSublevel) + 1;
        if (levelNum <= STAR_SEL_LAST_LEVEL_NUMBER) {
            if (levelNum >= STAR_SEL_TWO_DIGIT_LEVEL) {
                OAM::Render(0, OAM::NUMBERS[levelNum / STAR_SEL_TWO_DIGIT_LEVEL], numX = STAR_SEL_LEVEL_NUM_X_TWO_DIGITS, STAR_SEL_LEVEL_NUM_Y, STAR_SEL_DIGIT_PALETTE, -1, 0);
                numX += STAR_SEL_DIGIT_WIDTH;
            } else {
                numX = STAR_SEL_LEVEL_NUM_X;
            }
            OAM::Render(0, OAM::NUMBERS[levelNum % STAR_SEL_TWO_DIGIT_LEVEL], numX, STAR_SEL_LEVEL_NUM_Y, STAR_SEL_DIGIT_PALETTE, -1, 0);
        }
    }

    if (SublevelToLevel(gNextSublevel) <= COURSE_RAINBOW_CRUISE) {
        G3i_PerspectiveW_(FX_SinIdx(STAR_SEL_FOV_IDX), FX_CosIdx(STAR_SEL_FOV_IDX), FX32_CONST(4.0 / 3.0), FX32_ONE, FX32_CONST(5000), FX32_ONE, 1, 0);
        G3i_LookAt_(&sStarSelectCameraPos, &sStarSelectCameraUp, &sStarSelectCameraTarget, true,
                    (MtxFx43 *)&mtx);
        CopyToViewMat(&mtx);

        /* The plates are 0x18000 apart, centred on x = 0, and sit at y = 0x28000. */
        x = -((mPlateCount - 1) * STAR_SEL_PLATE_PITCH_3D / 2);
        for (i = 1; i <= mPlateCount; i++) {
            Matrix4x3_FromTranslation(&gScratchMtx, x, FX32_CONST(40), 0);
            if (i - 1 == mSelectedPlate) {
                Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, (gGlobalTimer * DEG(4.21875)));
                Matrix4x3_ApplyInPlaceToScale(&gScratchMtx, FX32_CONST(1.25), FX32_CONST(1.25), FX32_CONST(1.25));
            }
            idx = IsStarCollectedInLevel(gNextSublevel, i) == 0;
            plate = &models[idx];
            plate->mat4x3 = gScratchMtx;
            plate->Render(0);
            x += FX32_CONST(24);
        }

        for (i = 0; i < mPlateCount; i++) {
            if ((mPlateMask >> i) & 1) {
                if (i == mSelectedPlate) {
                    OAM::RenderSub(&gStarSelPlateMarkSelected, mPlateX[i], STAR_SEL_PLATE_MARK_Y);
                } else {
                    OAM::RenderSub(&gStarSelPlateMarkUnselected, mPlateX[i], STAR_SEL_PLATE_MARK_Y);
                }
            }
            OAM::Render(0, gStarSelPlateNumbers[i], mPlateX[i], STAR_SEL_PLATE_NUMBER_Y, -1, -1, 0);
        }

        if (mCursorShown != STAR_SEL_POINTER_HIDDEN) {
            if (mCursorTarget == STAR_SEL_CURSOR_PLATES) {
                OAM::RenderSub(&OAM::POINTER_DOWN, mPlateX[mSelectedPlate], STAR_SEL_PLATE_POINTER_Y);
            } else if (mCursorTarget == STAR_SEL_CURSOR_CHARS) {
                int slot = GetCursorCharacter();
                OAM::RenderSub(&OAM::POINTER_RIGHT, mCharX[slot] - STAR_SEL_CHAR_POINTER_DX, mCharY[slot] - STAR_SEL_CHAR_POINTER_DY);
            } else {
                OAM::RenderSub(&OAM::POINTER_RIGHT, STAR_SEL_FACE_POINTER_X, mFaceY + STAR_SEL_FACE_POINTER_DY);
            }
        }

        if (mAnimMode != STAR_SEL_ANIM_NONE) {
            if (mAnimMode == STAR_SEL_ANIM_FACE) {
                switch (mFaceAnimStep) {
                case 0:
                    mFaceScaleX += FX32_CONST(0.25);
                    if (mFaceScaleX >= FX32_CONST(1.5)) {
                        mFaceScaleX = FX32_CONST(1.5);
                        mFaceAnimStep = 1;
                    }
                    break;
                case 1:
                    mFaceScaleX -= FX32_CONST(0.25);
                    if (mFaceScaleX <= FX32_CONST(1.0)) {
                        mFaceScaleX = FX32_CONST(1.0);
                        mFaceAnimStep = STAR_SEL_FACE_STEP_SHRINK;
                    }
                    break;
                case STAR_SEL_FACE_STEP_SHRINK:
                    mFaceScaleX -= FX32_CONST(0.03125);
                    if (mExitDelay == 0) {
                        mFaceAnimStep = STAR_SEL_FACE_STEP_SPIN;
                    }
                    break;
                case STAR_SEL_FACE_STEP_SPIN:
                    mFaceScaleX += FX32_CONST(0.0625);
                    mFaceAngle += DEG(22.5);
                    break;
                }
                mFaceScaleY = mFaceScaleX;
            } else if (mAnimMode == STAR_SEL_ANIM_CHARACTER) {
                mIconScaleX =
                    (FX32_ONE - FX_CosIdx((u16)(s16)(mPulseAngle - DEG(90)) >> 4)) * STAR_SEL_PULSE_MUL + FX32_ONE;
                mIconScaleY = FX32_CONST(1.0);
                mPulseAngle = (mPulseAngle + DEG(22.5)) & 0x7fff; // 15 bits: the angle wraps every half turn
                if (mPulseAngle == DEG(90)) {
                    mAnimFlip ^= 1;
                }
                if (mIdleIconScale != 0) {
                    mIdleIconScale += FX32_CONST(1.0);
                    if (mIdleIconScale >= FX32_CONST(16.0)) {
                        mIdleIconScale = 0;
                    }
                }
            }
        }

        switch (gSaveBlock.file.mCharacter) {
        case SEL_CHAR_MARIO:
            OAM::Render(1, OAM::PLAYER_SELECT_MARIO, STAR_SEL_FACE_X, mFaceY, -1, -1, mFaceScaleX, mFaceScaleY,
                        (u16)mFaceAngle, -1);
            break;
        case SEL_CHAR_LUIGI:
            OAM::Render(1, OAM::PLAYER_SELECT_LUIGI, STAR_SEL_FACE_X, mFaceY, -1, -1, mFaceScaleX, mFaceScaleY,
                        (u16)mFaceAngle, -1);
            break;
        case SEL_CHAR_WARIO:
            OAM::Render(1, OAM::PLAYER_SELECT_WARIO, STAR_SEL_FACE_X, mFaceY, -1, -1, mFaceScaleX, mFaceScaleY,
                        (u16)mFaceAngle, -1);
            break;
        case SEL_CHAR_YOSHI:
            OAM::Render(1, OAM::PLAYER_SELECT_YOSHI, STAR_SEL_FACE_X, mFaceY, -1, -1, mFaceScaleX, mFaceScaleY,
                        (u16)mFaceAngle, -1);
            for (i = 0; i < STAR_SEL_NUM_STRIP_CHARS; i++) {
                pressY = 0;
                if (mPickedChar == i && mPickPressTimer != 0) {
                    pressY = STAR_SEL_PRESS_DEPTH;
                }
                if (SaveData::IsCharacterUnlocked(i) != 0) {
                    if (mAnimMode == STAR_SEL_ANIM_CHARACTER) {
                        if (i == GetCursorCharacter()) {
                            if (mAnimFlip == 0) {
                                OAM::Render(1, gStarSelCharSprites[i + STAR_SEL_NUM_STRIP_CHARS], mCharX[i], mCharY[i], -1,
                                            -1, mIconScaleX, mIconScaleY, 0, -1);
                                OAM::Render(1, gStarSelCharSprites[mCharSprite[i]], mCharX[i],
                                            mCharY[i], -1, -1, mIconScaleX, mIconScaleY, 0, -1);
                            } else {
                                OAM::Render(
                                    1, gStarSelCharSprites[mCharSprite[i ^ ((i != 0) ? 3 : 0)]], // swaps the Luigi and Wario slots: 1 ^ 3 = 2
                                    mCharX[i], mCharY[i], -1, -1, mIconScaleX, mIconScaleY, 0, -1);
                            }
                        } else if (mIdleIconScale != 0) {
                            OAM::Render(1, gStarSelCharSprites[i + STAR_SEL_NUM_STRIP_CHARS], mCharX[i], mCharY[i], -1, -1,
                                        mIdleIconScale, mIdleIconScale, 0, -1);
                            OAM::Render(1, gStarSelCharSprites[mCharSprite[i]], mCharX[i],
                                        mCharY[i], -1, -1, mIdleIconScale, mIdleIconScale, 0, -1);
                        }
                    } else {
                        OAM::RenderSub(gStarSelCharSprites[i + STAR_SEL_NUM_STRIP_CHARS], mCharX[i], pressY + mCharY[i]);
                        OAM::RenderSub(gStarSelCharSprites[mCharSprite[i]], mCharX[i],
                                       pressY + mCharY[i]);
                    }
                }
            }
            break;
        }

        if (mStripMode <= 1 || gSaveBlock.file.mCharacter != SEL_CHAR_YOSHI) {
            if (SublevelToLevel(gNextSublevel) <= COURSE_RAINBOW_CRUISE) {
                OAM::RenderSub(gStarSelBottomBarMainCourse, STAR_SEL_FACE_X, (mPromptYOffset >> 8) + STAR_SEL_BOTTOM_BAR_Y);
            } else {
                OAM::RenderSub(gStarSelBottomBarSecretCourse, STAR_SEL_FACE_X, (mPromptYOffset >> 8) + STAR_SEL_BOTTOM_BAR_Y);
            }
        }
    }
    return 1;
}

// vtable slot 6.
//
// The stylus-hit loop takes the touch x through a pointer to the slot's TouchInfo.
// The y byte is not a named local: it is read in the loop condition straight off
// gTouchInfo, and the compiler hoists that invariant read into the preheader itself,
// which is what gives it a fresh register (reading y through the same pointer
// shares its base register instead: 24 words differ). The slot index is a byte; a 32-bit index
// CSEs idx * 4 instead of refolding it for the edge read.
//
// Two scratch locals are shared between the character-pick branch and the stylus
// branch: `val` carries mCursorTarget in the first and the stylus-held
// flag in the second, `num` the picked character and then the plate count. The
// register allocator orders webs by where their variable is first assigned, so the
// sharing is what puts the plate count in r0 and the slot index in r2 at the loop;
// as four fresh locals they colour the other way round (re-measured: 8 words differ;
// splitting `val` alone still leaves 6).

extern "C" {
extern dFdBrightness_c *gSceneFader;
extern dFdColor_c gSceneColorFader;
}

/* Per frame of the star select: the touch and button picks of the star plates and the
 * character, then the fade into the course. */
s32 dScStarSel_c::Behavior() {
    u8 hit;
    int pressed;
    s32 cur;
    u32 found;
    s32 i;
    long tx;
    s32 num;
    u8 val;
    unsigned char idx;

    if (gSceneFader->IsAtStart() != 0) {
        DecIfAbove0_Byte(&mPlatePressTimer);
        DecIfAbove0_Byte(&mPickPressTimer);
        if (mExitDelay != 0 ||
            (SublevelToLevel(gNextSublevel) > COURSE_RAINBOW_CRUISE && IsButtonInputValid() != 0)) {
            if (mExitDelay != 0) {
                mExitDelay -= gFrameStep;
            }
            if (mExitDelay == 0 ||
                (SublevelToLevel(gNextSublevel) > COURSE_RAINBOW_CRUISE && IsButtonInputValid() != 0)) {
                StartSceneFade(PROFILE_STAGE, 0, FADE_COLOR_BLACK);
                gSceneColorFader.color = GX_RGB(31, 31, 31);
                if (SublevelToLevel(gNextSublevel) <= COURSE_RAINBOW_CRUISE) {
                    gNextStarId = mSelectedPlate + 1;
                } else {
                    gNextStarId = 1;
                }
            }
        } else if (mCursorShown != STAR_SEL_POINTER_HIDDEN && IsButtonInputValid() != 0) {
            val = mCursorTarget;
            if (val == 0 && mStripMode > 1 && gSaveBlock.file.mCharacter == SEL_CHAR_YOSHI) {
                mCursorTarget = STAR_SEL_CURSOR_FACE;
                Sound_PlayBank2_2D(NCS_SE_COURSE_IN_STAR_CURSOR);
            } else if (mAnimMode == STAR_SEL_ANIM_NONE) {
                if (val == 1) {
                    num = GetCursorCharacter();
                    gPlayerCharacters[0] = num;
                    gStarSelectPickedCharacter = num;
                    mPickedChar = num;
                    mPickPressTimer = gFrameStep * STAR_SEL_PRESS_FRAMES;
                    mAnimMode = STAR_SEL_ANIM_CHARACTER;
                } else {
                    mCursorTarget = STAR_SEL_CURSOR_FACE;
                    mPickedChar = STAR_SEL_PICKED_FACE;
                    mPickPressTimer = gFrameStep * STAR_SEL_FACE_PRESS_FRAMES;
                    mAnimMode = STAR_SEL_ANIM_FACE;
                }
                mExitDelay = STAR_SEL_EXIT_DELAY_FRAMES;
                Sound_PlayBank2_2D(gSaveBlock.file.mCharacter + NCS_SE_SYS_LETS_GO);
            }
        } else if (SublevelToLevel(gNextSublevel) <= COURSE_RAINBOW_CRUISE) {
            idx = gActivePlayerSlot;
            cur = mSelectedPlate;
            found = 0;
            val = gTouchInfo[idx].held;
            if (val != 0) {
                num = mPlateCount;
                i = 0;
                if (num > 0) {
                    TouchInfo *touch = &gTouchInfo[idx];
                    tx = touch->x;
                    do {
                        if ((u8)(tx - mPlateX[i] + 8) < 16 && gTouchInfo[idx].y < 40 && // a plate's touch zone: 16 px around its centre, in the top 40 px
                            ((mPlateMask >> i) & 1)) {
                            hit = (val != 0 && gTouchInfo[idx].edge != 0);
                            if (hit != 0 || cur != i) {
                                mPlatePressTimer = gFrameStep * STAR_SEL_PRESS_FRAMES;
                            }
                            if (cur != i) {
                                cur = i;
                                Sound_PlayBank2_2D(NCS_SE_COURSE_IN_STAR_CURSOR);
                            }
                            mCursorTarget = STAR_SEL_CURSOR_PLATES;
                            found = 1;
                            break;
                        }
                        i++;
                    } while (i < num);
                }
            }
            if (found == 0 && mCursorShown == STAR_SEL_POINTER_SHOWN && mCursorTarget == STAR_SEL_CURSOR_PLATES &&
                gSaveBlock.file.controllerMode == CONTROLLER_MODE_STANDARD) {
                if (gPadData[0].held & PAD_KEY_LEFT) {
                    pressed = gPadData[0].pressed & PAD_KEY_LEFT;
                    if (pressed != 0 || mPlateRepeatTimer == 0) {
                        mPlateRepeatTimer = pressed ? STAR_SEL_REPEAT_FIRST_FRAMES : STAR_SEL_REPEAT_HELD_FRAMES;
                        if (cur != 0) {
                            u8 mask = mPlateMask;
                            cur--;
                            while (!((mask >> cur) & 1)) {
                                cur--;
                            }
                            Sound_PlayBank2_2D(NCS_SE_COURSE_IN_STAR_CURSOR);
                        }
                    }
                } else if (gPadData[0].held & PAD_KEY_RIGHT) {
                    pressed = gPadData[0].pressed & PAD_KEY_RIGHT;
                    if (pressed != 0 || mPlateRepeatTimer == 0) {
                        mPlateRepeatTimer = pressed ? STAR_SEL_REPEAT_FIRST_FRAMES : STAR_SEL_REPEAT_HELD_FRAMES;
                        if (cur < mPlateCount - 1) {
                            u8 mask = mPlateMask;
                            cur++;
                            while (!((mask >> cur) & 1)) {
                                cur++;
                            }
                            Sound_PlayBank2_2D(NCS_SE_COURSE_IN_STAR_CURSOR);
                        }
                    }
                }
            }
            if (mSelectedPlate != cur) {
                mSelectedPlate = cur;
                Message::DisplayStarNameForStarSelect((s16)cur);
                mPlatePressTimer = gFrameStep * STAR_SEL_PRESS_FRAMES;
            }
            if (mAnimMode == STAR_SEL_ANIM_NONE) {
                UpdateCharacterSelect();
            }
        }

        if (SublevelToLevel(gNextSublevel) <= COURSE_RAINBOW_CRUISE) {
            if (mCursorShown == STAR_SEL_POINTER_HIDDEN) {
                if (IsButtonInputValid() != 0 ||
                    (gSaveBlock.file.controllerMode == CONTROLLER_MODE_STANDARD &&
                     (gPadData[gActivePlayerSlot].pressed & PAD_PLUS_KEY_MASK))) {
                    Sound_PlayBank2_2D(NCS_SE_COURSE_IN_STAR_CURSOR);
                    if (gSaveBlock.file.controllerMode == CONTROLLER_MODE_STANDARD && (gPadData[0].pressed & (PAD_KEY_LEFT | PAD_KEY_RIGHT))) {
                        mCursorShown = STAR_SEL_POINTER_WOKEN;
                    } else {
                        mCursorShown = STAR_SEL_POINTER_SHOWN;
                    }
                    if (SublevelToLevel(gNextSublevel) <= COURSE_RAINBOW_CRUISE) {
                        mCursorTarget = STAR_SEL_CURSOR_PLATES;
                    } else if (mStripMode > 1 && gSaveBlock.file.mCharacter == SEL_CHAR_YOSHI) {
                        mCursorTarget = STAR_SEL_CURSOR_CHARS;
                        if (mStripMode != STAR_SEL_STRIP_FIXED_ORDER) {
                            mCharCursor = 0;
                        } else {
                            mCharCursor = 1;
                        }
                    } else {
                        mCursorTarget = STAR_SEL_CURSOR_FACE;
                    }
                }
            } else if (mCursorShown == STAR_SEL_POINTER_WOKEN) {
                if (gPadData[0].pressed != 0) {
                    mCursorShown = STAR_SEL_POINTER_SHOWN;
                }
            } else if (gSaveBlock.file.controllerMode == CONTROLLER_MODE_STANDARD && (gPadData[0].held & (PAD_KEY_UP | PAD_KEY_DOWN))) {
                u16 keys = gPadData[0].pressed;
                if (keys & PAD_KEY_UP) {
                    if (mCursorTarget != STAR_SEL_CURSOR_PLATES) {
                        mCursorTarget -= 1;
                        if (mCursorTarget == STAR_SEL_CURSOR_CHARS) {
                            if (mStripMode > 1 && gSaveBlock.file.mCharacter == SEL_CHAR_YOSHI) {
                                if (mStripMode != STAR_SEL_STRIP_FIXED_ORDER) {
                                    mCharCursor = 0;
                                } else {
                                    mCharCursor = 1;
                                }
                            } else {
                                mCursorTarget = STAR_SEL_CURSOR_PLATES;
                            }
                        }
                        Sound_PlayBank2_2D(NCS_SE_COURSE_IN_STAR_CURSOR);
                    }
                } else if (keys & PAD_KEY_DOWN) {
                    if (mCursorTarget != STAR_SEL_CURSOR_FACE) {
                        mCursorTarget += 1;
                        if (mCursorTarget == STAR_SEL_CURSOR_CHARS) {
                            if (mStripMode > 1 && gSaveBlock.file.mCharacter == SEL_CHAR_YOSHI) {
                                if (mStripMode != STAR_SEL_STRIP_FIXED_ORDER) {
                                    mCharCursor = 0;
                                } else {
                                    mCharCursor = 1;
                                }
                            } else {
                                mCursorTarget = STAR_SEL_CURSOR_FACE;
                            }
                        }
                        Sound_PlayBank2_2D(NCS_SE_COURSE_IN_STAR_CURSOR);
                    }
                }
            }

            if (mStripMode <= 1 || gSaveBlock.file.mCharacter != SEL_CHAR_YOSHI) {
                if (mBounceDelay != 0) {
                    mBounceDelay -= 1;
                    if (mBounceDelay == 0) {
                        mPromptYOffset = 0;
                        mBounceLaunch = -STAR_SEL_BOUNCE_LAUNCH;
                        mBounceVelocity = mBounceLaunch;
                        mBouncePhase = 1;
                    }
                } else {
                    if (!(mBouncePhase & STAR_SEL_BOUNCE_BELOW)) {
                        mBounceVelocity += STAR_SEL_BOUNCE_GRAVITY;
                        if (mBounceVelocity >= 0) {
                            mBouncePhase = 1;
                        }
                    } else {
                        mBounceVelocity -= STAR_SEL_BOUNCE_GRAVITY;
                        if (mBounceVelocity >= 0) {
                            mBouncePhase = STAR_SEL_BOUNCE_BELOW_TURNED;
                        }
                    }
                    mPromptYOffset += mBounceVelocity;
                    if (mBouncePhase == 1 && mPromptYOffset >= 0) {
                        mBouncePhase = STAR_SEL_BOUNCE_BELOW;
                    } else if (mBouncePhase == STAR_SEL_BOUNCE_BELOW_TURNED && mPromptYOffset <= 0) {
                        mBounceLaunch += STAR_SEL_BOUNCE_DAMPING;
                        if (mBounceLaunch >= -STAR_SEL_BOUNCE_STOP) {
                            mBounceDelay = STAR_SEL_BOUNCE_DELAY_FRAMES;
                            mPromptYOffset = 0;
                        } else {
                            mBounceVelocity = mBounceLaunch;
                            mBouncePhase = 1;
                        }
                    }
                }
            }
        }
    }
    DecIfAbove0_Short(&mPlateRepeatTimer);
    return 1;
}

// vtable slot 3.
s32 dScStarSel_c::CleanupResources() {
    CleanCommonModelDataArr();
    Sound::UnsetPlayerVoiceGroup();
    GX_SetDispSelect(GX_DISP_SELECT_MAIN_SUB);
    return 1;
}

/* Runtime asset handles resolved through the overlay 0 file table. */
enum ZN12dScStarSel_c13InitResourcesEv_AssetId {
    ASSET_D_2D_BTM_ICON_NCG_BIN = 0x0229,
    ASSET_D_2D_BTM_ICON_NCL_BIN = 0x022a,
    ASSET_D_2D_PLAYER_SELECT_KOOPA_BG_NCG_BIN = 0x023f,
    ASSET_D_2D_PLAYER_SELECT_KOOPA_BG_NCL_BIN = 0x0240,
    ASSET_D_2D_PLAYER_SELECT_KOOPA_BG_NSC_BIN = 0x0241,
    ASSET_D_2D_PLAYER_SELECT_LUIGI_8BIT_NCG_BIN = 0x0242,
    ASSET_D_2D_PLAYER_SELECT_LUIGI_8BIT_NCL_BIN = 0x0243,
    ASSET_D_2D_PLAYER_SELECT_MARIO_8BIT_NCG_BIN = 0x0244,
    ASSET_D_2D_PLAYER_SELECT_MARIO_8BIT_NCL_BIN = 0x0245,
    ASSET_D_2D_PLAYER_SELECT_WARIO_8BIT_NCG_BIN = 0x0246,
    ASSET_D_2D_PLAYER_SELECT_WARIO_8BIT_NCL_BIN = 0x0247,
    ASSET_D_2D_PLAYER_SELECT_YOSHI_8BIT_NCG_BIN = 0x0248,
    ASSET_D_2D_PLAYER_SELECT_YOSHI_8BIT_NCL_BIN = 0x0249,
    ASSET_D_2D_SCENARIO_PLAYER_SELECT_COURSE_NUMBER_BG_NCG_BIN = 0x024a,
    ASSET_D_2D_SCENARIO_PLAYER_SELECT_COURSE_NUMBER_BG_NCL_BIN = 0x024b,
    ASSET_D_2D_SCENARIO_PLAYER_SELECT_COURSE_NUMBER_BG_NSC_BIN = 0x024c,
    ASSET_D_2D_SCENARIO_PLAYER_SELECT_NCG_BIN = 0x024d,
    ASSET_D_2D_SCENARIO_PLAYER_SELECT_NCL_BIN = 0x024e,
    ASSET_D_2D_SCENARIO_PLAYER_SELECT_COURSE_NUMBER_BG_F_NCG_BIN = 0x025f,
    ASSET_D_2D_SCENARIO_PLAYER_SELECT_COURSE_NUMBER_BG_G_NCG_BIN = 0x0260,
    ASSET_D_2D_SCENARIO_PLAYER_SELECT_COURSE_NUMBER_BG_I_NCG_BIN = 0x0261,
    ASSET_D_2D_SCENARIO_PLAYER_SELECT_COURSE_NUMBER_BG_S_NCG_BIN = 0x0262,
    ASSET_D_2D_SCENARIO_PLAYER_SELECT_F_NCG_BIN = 0x0263,
    ASSET_D_2D_SCENARIO_PLAYER_SELECT_G_NCG_BIN = 0x0264,
    ASSET_D_2D_SCENARIO_PLAYER_SELECT_I_NCG_BIN = 0x0265,
    ASSET_D_2D_SCENARIO_PLAYER_SELECT_S_NCG_BIN = 0x0266,
    ASSET_D_2D_CMN_ICON_E_NCG_BIN = 0x0269,
    ASSET_D_2D_CMN_ICON_F_NCG_BIN = 0x026a,
    ASSET_D_2D_CMN_ICON_G_NCG_BIN = 0x026c,
    ASSET_D_2D_CMN_ICON_I_NCG_BIN = 0x026e,
    ASSET_D_2D_CMN_ICON_S_NCG_BIN = 0x0270
};

/* recovered: real C++ method over include/dScStarSel_c.h -- vtable slot 0.
 *
 * Loads the star-select screen: sound group, VRAM banks, the two dExtSimpleModel_c members
 * (models[0]/models[1]), the per-language BG/OBJ graphics, the per-character
 * palette set, then derives the star row (mPlateMask, mSelectedPlate,
 * mPlateCount, mPlateX) and the character row (mCharX/mCharY/mCharSprite,
 * mStripMode).
 *
 * The star x positions are a u8 running value: the row is centred, so it starts
 * at 0x80 (odd count) or 0x92 (even count) minus half the count times the 0x23
 * pitch, and each star adds one pitch. Written as one u8 with if/else constant
 * arms, which is what keeps the value in the register the ternary lands in (r3)
 * and lets the loop's +0x23 temp take a fresh r1. */

extern "C" {
void Enable3dEngines(void);
void *LoadFile(int);
void DecompressLZ16(void *, void *);

extern u8 gMainScreenLayers;
extern u8 gSubScreenLayers;
}
int IsStarCollected(int, int);

/* Loads the star select: the course's star plates, the collected stars, the character
 * pick and the screens. */
s32 dScStarSel_c::InitResources() {
    void *file;
    s32 starNo;
    u8 collected;
    s32 anyMissing;
    u8 plate;
    u32 totalStars;
    u8 level;
    u8 count;
    u8 plateX;
    s32 i;
    s32 chr;
    u8 unlocked;
    s32 row;
    u8 charY;
    u8 charSprite;
    s32 placed;
    s32 stepIdx;
    s8 *yStep;
    s32 nextChr;
    u8 charX;

    LoadTextNarcs();
    LoadArchive(ARCHIVE_AR0);
    Enable3dEngines();
    Sound::LoadInitialGroup(STAR_SEL_SOUND_GROUP);
    if (gNextSublevel == SUBLEVEL_KOOPA1_BOSS || gNextSublevel == SUBLEVEL_KOOPA2_BOSS ||
        gNextSublevel == SUBLEVEL_KOOPA3_BOSS) {
        Sound::LoadAndSetMusic_Layer1(NCS_BGM_KUPPAMSG);
        Sound_PlayBank3_2D(NCS_SE_SCT_KPP_MESSAGE_MUTE);
    } else {
        Sound::LoadAndSetMusic_Layer1(NCS_BGM_START);
    }
    GX_SetDispSelect(GX_DISP_SELECT_MAIN_SUB);
    ::Initialise3dGraphics(0);
    G3X_SetClearColor(GX_RGB(31, 31, 31), 0x1F, GX_RGB(31, 31, 31), GX_RGB(31, 1, 0), false); // second argument: the clear alpha, 31 = opaque
    GX::DisableAllBanks();
    GX_SetBankForTex(GX_VRAM_TEX_01_AB);
    GX_SetBankForTexPltt(GX_VRAM_TEXPLTT_01234_EF);
    GX_SetBankForBG(GX_VRAM_BG_128_C);
    GX_SetBankForOBJ(GX_VRAM_OBJ_16_G);
    GX_SetBankForSubBG(GX_VRAM_SUB_BG_32_H);
    GX_SetBankForSubOBJ(GX_VRAM_SUB_OBJ_128_D);
    GX_SetBankForSubOBJExtPltt(GX_VRAM_SUB_OBJEXTPLTT_0_I);
    GX_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
    GXS_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BG0_AS_3D);
    GXS_SetGraphicsMode(GX_BGMODE_0);
    GX_SetBGScrOffset(1);
    GX_SetPower(GX_POWER_ALL);
    GX_DispOn();
    GXS_DispOn();
    G3X_SetFog(false, 0, STAR_SEL_FOG_SHIFT, FX32_ONE);
    InitialiseVramGlobals();
    models[0].LoadAndSetFile(FILE_OBJ_STAR_BMD, 1, -1);
    models[1].LoadAndSetFile(FILE_OBJ_STAR_KARA_BMD, 1, -1);
    G2_SetBG0Priority(STAR_SEL_BG0_PRIORITY);
    gMainScreenLayers = DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG3 | DISPLAY_LAYER_OBJ;
    G2_SetBG3Priority(0);
    G2_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xb800,
                         GX_BG_CHARBASE_0x00000);
    G2_BG3Mosaic(0);
    LoadFont(0);
    if (SublevelToLevel(gNextSublevel) >= COURSE_KOOPA1) {
        G2_SetBG2Priority(1);
        G2_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xb000,
                             GX_BG_CHARBASE_0x10000);
        G2_BG2Mosaic(0);
        file = LoadFile(ASSET_D_2D_PLAYER_SELECT_KOOPA_BG_NCG_BIN);
        DecompressLZ16(file, G2_GetBG2CharPtr());
        Deallocate(file);
        file = LoadFile(ASSET_D_2D_PLAYER_SELECT_KOOPA_BG_NCL_BIN);
        GX_LoadBGPltt(file, 0, STAR_SEL_BG_PLTT_SIZE);
        GXS_LoadBGPltt(file, 0, STAR_SEL_SUB_BACKDROP_BYTES);
        Deallocate(file);
        file = LoadFile(ASSET_D_2D_PLAYER_SELECT_KOOPA_BG_NSC_BIN);
        DecompressLZ16(file, G2_GetBG2ScrPtr());
        Deallocate(file);
        SetBg2Offset(0, 0);
        gMainScreenLayers |= DISPLAY_LAYER_BG2;
        gMainScreenLayers &= ~DISPLAY_LAYER_BG0;
    } else {
        G2_SetBG2Priority(1);
        G2_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xb000,
                             GX_BG_CHARBASE_0x10000);
        G2_BG2Mosaic(0);
        if (GetOwnerLanguage() == OS_LANGUAGE_SPANISH) {
            file = LoadFile(ASSET_D_2D_SCENARIO_PLAYER_SELECT_COURSE_NUMBER_BG_S_NCG_BIN);
        } else if (GetOwnerLanguage() == OS_LANGUAGE_ITALIAN) {
            file = LoadFile(ASSET_D_2D_SCENARIO_PLAYER_SELECT_COURSE_NUMBER_BG_I_NCG_BIN);
        } else if (GetOwnerLanguage() == OS_LANGUAGE_GERMAN) {
            file = LoadFile(ASSET_D_2D_SCENARIO_PLAYER_SELECT_COURSE_NUMBER_BG_G_NCG_BIN);
        } else if (GetOwnerLanguage() == OS_LANGUAGE_FRENCH) {
            file = LoadFile(ASSET_D_2D_SCENARIO_PLAYER_SELECT_COURSE_NUMBER_BG_F_NCG_BIN);
        } else {
            file = LoadFile(ASSET_D_2D_SCENARIO_PLAYER_SELECT_COURSE_NUMBER_BG_NCG_BIN);
        }
        DecompressLZ16(file, G2_GetBG2CharPtr());
        Deallocate(file);
        file = LoadFile(ASSET_D_2D_SCENARIO_PLAYER_SELECT_COURSE_NUMBER_BG_NCL_BIN);
        GX_LoadBGPltt(file, 0, STAR_SEL_BG_PLTT_SIZE);
        Deallocate(file);
        file = LoadFile(ASSET_D_2D_SCENARIO_PLAYER_SELECT_COURSE_NUMBER_BG_NSC_BIN);
        DecompressLZ16(file, G2_GetBG2ScrPtr());
        Deallocate(file);
        SetBg2Offset(0, -STAR_SEL_BG_SCROLL_Y);
        gMainScreenLayers |= DISPLAY_LAYER_BG2;
        GXS_LoadBGPltt(&sStarSelectSubBackdropColor, 0, STAR_SEL_SUB_BACKDROP_BYTES);
    }
    if (GetOwnerLanguage() == OS_LANGUAGE_SPANISH) {
        file = LoadFile(ASSET_D_2D_CMN_ICON_S_NCG_BIN);
    } else if (GetOwnerLanguage() == OS_LANGUAGE_ITALIAN) {
        file = LoadFile(ASSET_D_2D_CMN_ICON_I_NCG_BIN);
    } else if (GetOwnerLanguage() == OS_LANGUAGE_GERMAN) {
        file = LoadFile(ASSET_D_2D_CMN_ICON_G_NCG_BIN);
    } else if (GetOwnerLanguage() == OS_LANGUAGE_FRENCH) {
        file = LoadFile(ASSET_D_2D_CMN_ICON_F_NCG_BIN);
    } else {
        file = LoadFile(ASSET_D_2D_CMN_ICON_E_NCG_BIN);
    }
    DecompressLZ16(file, G2_GetOBJCharPtr());
    Deallocate(file);
    file = LoadFile(ASSET_D_2D_BTM_ICON_NCG_BIN);
    DecompressLZ16(file, (u8 *)G2_GetOBJCharPtr() + STAR_SEL_OBJ_CHAR_OFFSET);
    Deallocate(file);
    if (GetOwnerLanguage() == OS_LANGUAGE_SPANISH) {
        file = LoadFile(STAR_SEL_ARCHIVE_ES + STAR_SEL_PLTT_FILE_INDEX);
    } else if (GetOwnerLanguage() == OS_LANGUAGE_ITALIAN) {
        file = LoadFile(STAR_SEL_ARCHIVE_IT + STAR_SEL_PLTT_FILE_INDEX);
    } else if (GetOwnerLanguage() == OS_LANGUAGE_GERMAN) {
        file = LoadFile(STAR_SEL_ARCHIVE_DE + STAR_SEL_PLTT_FILE_INDEX);
    } else if (GetOwnerLanguage() == OS_LANGUAGE_FRENCH) {
        file = LoadFile(STAR_SEL_ARCHIVE_FR + STAR_SEL_PLTT_FILE_INDEX);
    } else {
        file = LoadFile(STAR_SEL_ARCHIVE_EN + STAR_SEL_PLTT_FILE_INDEX);
    }
    GX_LoadOBJPltt(file, 0, STAR_SEL_OBJ_LANG_PLTT_SIZE);
    Deallocate(file);
    file = LoadFile(ASSET_D_2D_BTM_ICON_NCL_BIN);
    GX_LoadOBJPltt(file, STAR_SEL_OBJ_LANG_PLTT_SIZE, STAR_SEL_OBJ_ICON_PLTT_SIZE);
    Deallocate(file);
    if (GetOwnerLanguage() == OS_LANGUAGE_SPANISH) {
        file = LoadFile(ASSET_D_2D_SCENARIO_PLAYER_SELECT_S_NCG_BIN);
    } else if (GetOwnerLanguage() == OS_LANGUAGE_ITALIAN) {
        file = LoadFile(ASSET_D_2D_SCENARIO_PLAYER_SELECT_I_NCG_BIN);
    } else if (GetOwnerLanguage() == OS_LANGUAGE_GERMAN) {
        file = LoadFile(ASSET_D_2D_SCENARIO_PLAYER_SELECT_G_NCG_BIN);
    } else if (GetOwnerLanguage() == OS_LANGUAGE_FRENCH) {
        file = LoadFile(ASSET_D_2D_SCENARIO_PLAYER_SELECT_F_NCG_BIN);
    } else {
        file = LoadFile(ASSET_D_2D_SCENARIO_PLAYER_SELECT_NCG_BIN);
    }
    DecompressLZ16(file, G2S_GetOBJCharPtr());
    Deallocate(file);
    file = LoadFile(ASSET_D_2D_SCENARIO_PLAYER_SELECT_NCL_BIN);
    GXS_LoadOBJPltt(file, 0, STAR_SEL_SUB_OBJ_PLTT_SIZE);
    Deallocate(file);
    gPlayerCharacters[0] = gSaveBlock.file.mCharacter;
    switch (gSaveBlock.file.mCharacter) {
    case SEL_CHAR_MARIO:
        file = LoadFile(ASSET_D_2D_PLAYER_SELECT_MARIO_8BIT_NCG_BIN);
        DecompressLZ16(file, (u8 *)G2S_GetOBJCharPtr() + STAR_SEL_SUB_OBJ_CHAR_OFFSET);
        Deallocate(file);
        file = LoadFile(ASSET_D_2D_PLAYER_SELECT_MARIO_8BIT_NCL_BIN);
        GXS_BeginLoadOBJExtPltt();
        GXS_LoadOBJExtPltt(file, 0, STAR_SEL_SUB_OBJ_PLTT_SIZE);
        GXS_EndLoadOBJExtPltt();
        Deallocate(file);
        break;
    case SEL_CHAR_LUIGI:
        file = LoadFile(ASSET_D_2D_PLAYER_SELECT_LUIGI_8BIT_NCG_BIN);
        DecompressLZ16(file, (u8 *)G2S_GetOBJCharPtr() + STAR_SEL_SUB_OBJ_CHAR_OFFSET);
        Deallocate(file);
        file = LoadFile(ASSET_D_2D_PLAYER_SELECT_LUIGI_8BIT_NCL_BIN);
        GXS_BeginLoadOBJExtPltt();
        GXS_LoadOBJExtPltt(file, 0, STAR_SEL_SUB_OBJ_PLTT_SIZE);
        GXS_EndLoadOBJExtPltt();
        Deallocate(file);
        break;
    case SEL_CHAR_WARIO:
        file = LoadFile(ASSET_D_2D_PLAYER_SELECT_WARIO_8BIT_NCG_BIN);
        DecompressLZ16(file, (u8 *)G2S_GetOBJCharPtr() + STAR_SEL_SUB_OBJ_CHAR_OFFSET);
        Deallocate(file);
        file = LoadFile(ASSET_D_2D_PLAYER_SELECT_WARIO_8BIT_NCL_BIN);
        GXS_BeginLoadOBJExtPltt();
        GXS_LoadOBJExtPltt(file, 0, STAR_SEL_SUB_OBJ_PLTT_SIZE);
        GXS_EndLoadOBJExtPltt();
        Deallocate(file);
        break;
    case SEL_CHAR_YOSHI:
        file = LoadFile(ASSET_D_2D_PLAYER_SELECT_YOSHI_8BIT_NCG_BIN);
        DecompressLZ16(file, (u8 *)G2S_GetOBJCharPtr() + STAR_SEL_SUB_OBJ_CHAR_OFFSET);
        Deallocate(file);
        file = LoadFile(ASSET_D_2D_PLAYER_SELECT_YOSHI_8BIT_NCL_BIN);
        GXS_BeginLoadOBJExtPltt();
        GXS_LoadOBJExtPltt(file, 0, STAR_SEL_SUB_OBJ_PLTT_SIZE);
        GXS_EndLoadOBJExtPltt();
        Deallocate(file);
        break;
    }

    level = SublevelToLevel(gNextSublevel);
    if ((u32)level <= STAR_SEL_LAST_COURSE_LEVEL) {
        collected = 0;
        anyMissing = 0;
        plate = 0;
        totalStars = CountStarsCollectedInLevelToDisplay(level);
        if (IsStarCollected(level, 0) != 0) {
            totalStars = (u8)(totalStars - 1);
        }
        mSelectedPlate = STAR_SEL_PLATE_NONE;
        mPlateMask = 0;
        starNo = 1;
        if ((u32)collected < totalStars) {
            do {
                if (IsStarCollected(level, starNo) != 0) {
                    mPlateMask |= (u8)(1 << plate);
                    collected += 1;
                } else {
                    if (mSelectedPlate == STAR_SEL_PLATE_NONE) {
                        mSelectedPlate = plate;
                        mPlateMask |= (u8)(1 << plate);
                    }
                    anyMissing = 1;
                }
                plate += 1;
                starNo += 1;
            } while ((u32)collected < totalStars);
        }
        mPlateCount = plate;
        if ((anyMissing == 0) && (totalStars != STAR_SEL_STARS_PER_COURSE)) {
            mPlateCount += 1;
            if (mSelectedPlate == STAR_SEL_PLATE_NONE) {
                mSelectedPlate = plate;
                mPlateMask |= (u8)(1 << plate);
            }
        }
        if (mSelectedPlate == STAR_SEL_PLATE_NONE) {
            mSelectedPlate = 0;
        }
        count = mPlateCount;
        if (count & 1)
            plateX = STAR_SEL_FACE_X;
        else
            plateX = STAR_SEL_PLATE_X_EVEN;
        plateX -= (count >> 1) * STAR_SEL_PLATE_PITCH;
        for (i = 0; i < mPlateCount; i++) {
            mPlateX[i] = plateX;
            plateX += STAR_SEL_PLATE_PITCH;
        }
    }

    if (SublevelToLevel(gNextSublevel) <= COURSE_EX_WARIO) {
        Message::DisplayCourseNameForStarSelect((s16)SublevelToLevel(gNextSublevel));
        if (SublevelToLevel(gNextSublevel) <= COURSE_RAINBOW_CRUISE) {
            Message::DisplayStarNameForStarSelect(mSelectedPlate);
        }
        SetBg3Offset(0, -STAR_SEL_BG_SCROLL_Y);
    } else {
        gMainScreenLayers &= ~DISPLAY_LAYER_BG3;
    }

    chr = 0;
    mStripMode = 0;
    do {
        if (SaveData::IsCharacterUnlocked(chr) != 0) {
            mStripMode++;
        }
        chr += 1;
    } while (chr < STAR_SEL_NUM_CHARACTERS);

    if (SublevelToLevel(gNextSublevel) <= COURSE_RAINBOW_CRUISE) {
        if ((mStripMode != 1) && (gSaveBlock.file.mCharacter == SEL_CHAR_YOSHI)) {
            mFaceY = STAR_SEL_FACE_Y_LOW;
            mBounceDelay = 0;
        } else {
            mFaceY = STAR_SEL_FACE_Y;
            mBounceDelay = 0;
        }
        unlocked = mStripMode;
        row = unlocked - 1;
        charX = sStarSelectCharXStart[row];
        charY = sStarSelectCharYStart[row];
        if ((u32)unlocked > 1U) {
            placed = 0;
            nextChr = 0;
            charSprite = sStarSelectCharSpriteStart[row];
            stepIdx = (unlocked - 2) * STAR_SEL_NUM_CHARACTERS; // unlocked is at least 2 here: the first unlock count with a step table row
            if (row > 0) {
                yStep = &sStarSelectCharYStep[stepIdx];
                do {
                    if (SaveData::IsCharacterUnlocked(nextChr) != 0) {
                        mCharX[nextChr] = charX;
                        mCharY[nextChr] = charY;
                        mCharSprite[nextChr] = charSprite;
                        placed += 1;
                        charX = (charX + sStarSelectCharXStep[stepIdx]);
                        charY = (charY + *yStep);
                        charSprite = (charSprite + 1);
                        yStep += 1;
                        stepIdx += 1;
                    }
                    nextChr += 1;
                } while (placed < (mStripMode - 1));
            }
        }
    }

    mPickedChar = STAR_SEL_PICKED_NONE;
    mCursorShown = 0;
    mCursorTarget = 0;
    mFaceScaleX = FX32_CONST(1.0);
    mFaceScaleY = FX32_CONST(1.0);
    mIdleIconScale = FX32_CONST(1.0);
    mFaceAngle = 0;
    mAnimMode = 0;
    mFaceAnimStep = 0;
    mFaceAngle = 0;
    mBounceDelay = STAR_SEL_BOUNCE_DELAY_FRAMES;
    mAnimFlip = 0;
    gSubScreenLayers = DISPLAY_LAYER_OBJ;
    GX_SetVisiblePlane(gMainScreenLayers);
    GXS_SetVisiblePlane(DISPLAY_LAYER_OBJ);
    mLifeIcon = gSaveBlock.file.mCharacter;
    gFrameStep = 1;
    return 1;
}

/* Reconstructed source-style name: SM64DS proves dScStarSel_c through RTTI,
 * allocation size, vtable identity, and the STAR_SELECT registry profile;
 * later EAD lineage supplies classInit. Exact original spelling is not
 * preserved. Historical alias: StarSelect_Spawn. */
dScStarSel_c *dScStarSel_c_classInit(void) {
    return new dScStarSel_c;
}

extern "C" {
/* Sub-screen BG palette entry 0, the backdrop colour (0x7fff, white):
   InitResources loads these two bytes with GXS_LoadBGPltt(.., 0, 2). */
u16 sStarSelectSubBackdropColor = 32767;
/* The inverse lookup visits three entries; mode 4 bounds the cursor to 0..2. */
u8 sStarSelectCharacterOrder[3] = {1, 0, 2};
/* The character strip's layout, indexed by the unlocked count minus one.
   With two or more characters unlocked, InitResources gives the first of
   them its mCharY, mCharSprite and mCharX from these three tables. */
u8 sStarSelectCharYStart[4] = {0, 72, 72, 72};
u8 sStarSelectCharSpriteStart[4] = {0, 0, 1, 0};
u8 sStarSelectCharXStart[4] = {0, 128, 92, 128};
/* Divisors for the hundreds, tens and units digits. */
u16 sStarSelectDecimalDivisors[3] = {100, 10, 1};
/* Each later unlocked character's mCharY and mCharX step, four entries per
   unlocked count of two, three and four. Four-slot strides are observed;
   unused slots do not prove original bounds. */
s8 sStarSelectCharYStep[12] = {0, 0, 0, 0, 0, 0, 0, 0, 32, 0, 0, 0};
s16 sStarSelectCharXStep[12] = {0, 0, 0, 0, 72, 0, 0, 0, -68, 136, 0, 0};
BaseSpawnInfo<dScStarSel_c> g_profile_STAR_SELECT = {dScStarSel_c_classInit, 4, 7};
}
