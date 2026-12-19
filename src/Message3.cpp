//cpp
/* VS-mode text. LoadFont3D brings in the font, LoadTextVS picks the language
 * table, and the display entry points draw into the main and sub backgrounds.
 *
 * This is the single-player Message text code built a second time for the VS
 * mode, against its own globals. With relocations masked, nine functions here
 * are word-identical to their single-player twins, in the same order:
 * GetLanguageIndexVS, AddChoiceVS, AddCharPairVS, AddCharVS, LayoutLineVS,
 * SetTextGlobalsVS, DisplayCenteredMessageVS (DisplayCenteredMessage), Message_DrawLineBG2VS and
 * Message_DrawCenteredLineVS. The other functions are VS variants of other
 * sizes. Twins take the single-player name plus `VS` where that name exists.
 *
 * leftovers:
 * - defer_codegen is off so this file emits in source order. The per-function
 *   optimization pragmas are brackets.
 * - gVsMsgLineTiles is a volatile macro in DrawPlayerNameVS only. decl_common.h
 *   spells that byte plain, and the other functions in this file read it plain.
 * - LayoutLineVS calls the handler as (MSG_GEN_TEXT_FUNCS_VS + idx)[-1](), the
 *   spelling of its single-player twin; MSG_GEN_TEXT_FUNCS_VS[idx - 1]() subtracts
 *   first, a 6-word DIFF.
 * - DrawLineVS writes the spill-over store as (&dst[wordIdx])[8] and keeps
 *   the char-cast gVsMsgGlyphBuffer read: dst[wordIdx + 8] grows the function by
 *   4 bytes, and indexing gVsMsgGlyphBuffer shrinks it by 8.
 *   Kept (#821 r82): gVsMsgGlyphBuffer[i + j * MSG_GLYPH_HEIGHT], *(gVsMsgGlyphBuffer + ...) and
 *   (gVsMsgGlyphBuffer + j * 16)[i] -> 0x180 or 55 words off of 0x188.
 * - SetTextGlobalsVS keeps the r2/r3 temps. One expression reorders the load
 *   of *(r2 + 4) against the store of r3.
 * - The func_ helpers have no evidenced name yet.
 */

#pragma defer_codegen off
#include "types.h"
#include "nitro/hw/registers.h"
#include "decl_common.h"
#include "PlayerInput.h"
#include "private/controller_input.h"
#include "SaveData.h"
#include "Message.h"
#include "MessageBank.h"
#include "nitro/gx/g2.h"
#include "nitro/gx/gx_bgcnt.h"
#include "nitro/gx/gx.h"
#include "private/mb_views.h"
#include "owner_language_ids.h"
#include "nitro/pad/pad_keys.h"

struct OamAttr;

extern "C" {
/* The VS renderer's state, one twin per single-player global of Message.cpp
   (gVsMsgState for gMsgState, and so on), then the per-glyph width table
   gVsMsgCharWidths and the 0xf00-byte tile buffer gVsMsgGlyphBuffer the text is
   composed into. */
u8 gVsMsgBoxLeft;
u8 gVsMsgScrollStep;
u8 gVsMsgBoxWinTop;
u8 gVsMsgLineTiles;
u8 gVsMsgLineIndent;
u8 gVsMsgChoiceLine;
u8 gVsNamePlayerSlot;
u8 gVsMsgLineWidth;
u8 gVsMsgBoxWinLeft;
u8 gVsMsgAppendToLine;
u8 gVsMsgDrawOnSubBg0;
u8 gVsMsgChoiceResult;
u8 gVsMsgBoxOpen;
u8 gVsPlayerNameLength;
u8 gVsMsgChoiceMode;
u8 gVsLoadedFontKind;
u8 gVsMsgOpenAnimStep;
u8 gVsMsgDrawnLines;
u8 gVsMsgStateAfterOpen;
u8 gVsMsgClosing;
u8 gVsMsgLineIndex;
u8 gVsMsgBoxCenterY;
u8 gVsMsgPageScrolls;
u8 gVsMsgState;
u8 gVsMsgPenXInTile;
u8 gVsMsgChoiceIndex;
u8 gVsMsgBoxStyle;
u8 gVsMsgCharCount;
u8 gVsMsgBg2NextTile;
u8 gVsMsgBoxTop;
u8 gVsMsgBoxCenterX;
s16 gVsCurrentMsgId;
s16 gVsMsgChoiceTouchAnchorY;
s16 gVsMsgChoiceTouchDragY;
u8 gVsMsgChoicePositions[4];
int *gVsMessageInfoSection;
int gVsMessageDataSection;
int gVsCurrentMsgEntry;
int gVsMessageBankHeader;
int gVsMessageEntries;
u8 *gVsMsgTextCursor;
void *gVsMsgFontWorkBuffer;
int gVsMessageBankBase;
int gVsMsgTextCodeIndex;
int gVsMsgGlyphCount;
u8 gVsMsgCharWidths[0x3c];
u32 gVsMsgGlyphBuffer[0x3c0];
extern u8 sSmallFontGlyphWidths[];
extern u8 sLargeFontGlyphWidths[];
extern s32 gFrameStep;
extern u32 gNextActorUpdateMask;
extern u8 gSubScreenLayers;
extern u8 gMainScreenLayers;
extern u16 gPadDataPressed[];
extern s32 gGlobalTimer;
extern struct OamAttr gMessageWaitMarkerTinted;
extern struct OamAttr gMessageWaitMarker;
extern struct OamAttr gMessageChoiceCursor;
extern struct OamAttr gMessageChoiceCursorBlink;
extern int sVsMessagesFrench[296];
extern int sVsMessagesEnglish[328];
extern int sVsMessagesItalian[344];
extern int sVsMessagesSpanish[368];
extern int sVsMessagesGerman[376];
extern const u16 sJapaneseGlyphToUnicode[256] = {
    0xff10, 0xff11, 0xff12, 0xff13, 0xff14, 0xff15, 0xff16, 0xff17, 0xff18, 0xff19, 0xff21, 0xff22,
    0xff23, 0xff24, 0xff25, 0xff26, 0xff27, 0xff28, 0xff29, 0xff2a, 0xff2b, 0xff2c, 0xff2d, 0xff2e,
    0xff2f, 0xff30, 0xff31, 0xff32, 0xff33, 0xff34, 0xff35, 0xff36, 0xff37, 0xff38, 0xff39, 0xff3a,
    0x300c, 0x300d, 0xff1f, 0xff01, 0x301c, 0xff0c, 0x0000, 0x0000, 0x0000, 0xff41, 0xff42, 0xff43,
    0xff44, 0xff45, 0xff46, 0xff47, 0xff48, 0xff49, 0xff4a, 0xff4b, 0xff4c, 0xff4d, 0xff4e, 0xff4f,
    0xff50, 0xff51, 0xff52, 0xff53, 0xff54, 0xff55, 0xff56, 0xff57, 0xff58, 0xff59, 0xff5a, 0x2212,
    0xff0e, 0x0060, 0xff1a, 0xff1b, 0xff06, 0x3000, 0xff0f, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000,
};
extern const u16 sLatinGlyphToUnicode[256] = {
    0x0030, 0x0031, 0x0032, 0x0033, 0x0034, 0x0035, 0x0036, 0x0037, 0x0038, 0x0039, 0x0041, 0x0042,
    0x0043, 0x0044, 0x0045, 0x0046, 0x0047, 0x0048, 0x0049, 0x004a, 0x004b, 0x004c, 0x004d, 0x004e,
    0x004f, 0x0050, 0x0051, 0x0052, 0x0053, 0x0054, 0x0055, 0x0056, 0x0057, 0x0058, 0x0059, 0x005a,
    0,      0,      0x003f, 0x0021, 0xff5e, 0x002c, 0x201c, 0x201d, 0x2022, 0x0061, 0x0062, 0x0063,
    0x0064, 0x0065, 0x0066, 0x0067, 0x0068, 0x0069, 0x006a, 0x006b, 0x006c, 0x006d, 0x006e, 0x006f,
    0x0070, 0x0071, 0x0072, 0x0073, 0x0074, 0x0075, 0x0076, 0x0077, 0x0078, 0x0079, 0x007a, 0x002d,
    0x002e, 0x0027, 0x003a, 0x003b, 0x0026, 0x0020, 0x002f, 0x00a0, 0x20ac, 0x00a0, 0x201a, 0x0192,
    0x201e, 0x2026, 0x2020, 0x2021, 0x005e, 0x2030, 0x0160, 0x003c, 0x0152, 0x00a0, 0x017d, 0x00a0,
    0x00a0, 0x2018, 0x2019, 0x00a0, 0x00a0, 0x2022, 0x2013, 0x2014, 0x007e, 0x2122, 0x0161, 0x003e,
    0x0153, 0x00a0, 0x017e, 0x0178, 0x00a0, 0x00a1, 0x00a2, 0x00a3, 0x00a4, 0x00a5, 0x00a6, 0x00a7,
    0x00a8, 0x00a9, 0x00aa, 0x00ab, 0x00ac, 0x00ad, 0x00ae, 0x00af, 0x00b0, 0x00b1, 0x00b2, 0x00b3,
    0x00b4, 0x00b5, 0x00b6, 0x00b7, 0x00b8, 0x00b9, 0x00ba, 0x00bb, 0x00bc, 0x00bd, 0x00be, 0x00bf,
    0x00c0, 0x00c1, 0x00c2, 0x00c3, 0x00c4, 0x00c5, 0x00c6, 0x00c7, 0x00c8, 0x00c9, 0x00ca, 0x00cb,
    0x00cc, 0x00cd, 0x00ce, 0x00cf, 0x00d0, 0x00d1, 0x00d2, 0x00d3, 0x00d4, 0x00d5, 0x00d6, 0x00d7,
    0x00d8, 0x00d9, 0x00da, 0x00db, 0x00dc, 0x00dd, 0x00de, 0x00df, 0x00e0, 0x00e1, 0x00e2, 0x00e3,
    0x00e4, 0x00e5, 0x00e6, 0x00e7, 0x00e8, 0x00e9, 0x00ea, 0x00eb, 0x00ec, 0x00ed, 0x00ee, 0x00ef,
    0x00f0, 0x00f1, 0x00f2, 0x00f3, 0x00f4, 0x00f5, 0x00f6, 0x00f7, 0x00f8, 0x00f9, 0x00fa, 0x00fb,
    0x00fc, 0x00fd, 0x00fe, 0x00ff, 0x0028, 0x0029, 0x002a, 0x005b, 0x005d, 0x00a0, 0x00a0, 0x00a0,
    0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0,
    0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0,
    0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0, 0x00a0,
    0x00a0, 0x00a0, 0x00a0, 0x00a0,
};
/* Declared before the place-value row: equal size 8 emits in reverse. */
u8 sVsStarGlyphPairs[8] __attribute__((aligned(2))) = {242, 244, 246, 248, 250, 252, 254, 0};
u16 sVsDecimalPlaceValues[4] = {100, 10, 1, 0};
u8 gVsPlayerNameGlyphs[12] = {
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0,
};
u8 sVsDigitGlyphs[12] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0, 0};
void (*MSG_GEN_TEXT_FUNCS_VS[3])(void) = {
    (void (*)(void))&Message::AddNumberVS,
    (void (*)(void))&Message::AddChoiceVS,
    (void (*)(void))&Message::AddCharPairVS,
};
u32 sVsGlyphRowLowMasks[8] = {
    0x00000000, 0x0000000f, 0x000000ff, 0x00000fff, 0x0000ffff, 0x000fffff, 0x00ffffff, 0x0fffffff,
};
int sVsTextColorMasks[8] = {
    0xffffffff, 0xdddddddd, 0xbbbbbbbb, 0x99999999, 0x77777777, 0x55555555, 0x33333333, 0x11111111,
};
u32 sVsGlyphRowHighMasks[8] = {
    0xffffffff, 0xfffffff0, 0xffffff00, 0xfffff000, 0xffff0000, 0xfff00000, 0xff000000, 0xf0000000,
};

extern MBUserInfo *Link_GetPlayerProfile(int idx);
extern void DecompressLZ16(void *src, void *dst);
extern void *LoadFile(int handle);
#include "OAM.h"
#include "nitro/mi/memory.h"

/* Slot 0's nx/ny are gControllerInputsNx/gControllerInputsNy. The record stride is 0x18. */
extern ControllerInput gControllerInputs[];
}
extern u8 NumStars(void);
extern int NumRabbitsCaught(void);
void Message_DrawLineBG2VS(void);

/* The text cursor's current control record (gVsMsgTextCursor). Bytes 0..2
 * (escape, length, command) follow the text format and are not read here. Bytes 3 and 4 are
 * a big-endian argument; 5 and 6 are the number-format mode and base. */
struct MsgTextChar {
    u8 escape;
    u8 length;
    u8 command;
    u8 indexHi; /* 3 */
    u8 indexLo; /* 4 */
    u8 mode;    /* 5 */
    u8 base;    /* 6 */
};

inline bool CharDiffers(u16 a, u16 b) {
    return a != b;
}

s32 GetLanguageIndexVS(void) {
    s32 lang = GetOwnerLanguage();
    switch (lang) {
    case OWNER_LANGUAGE_FRENCH:
        return VS_LANGUAGE_FRENCH;
    case OWNER_LANGUAGE_GERMAN:
        return VS_LANGUAGE_GERMAN;
    case OWNER_LANGUAGE_ITALIAN:
        return VS_LANGUAGE_ITALIAN;
    case OWNER_LANGUAGE_SPANISH:
        return VS_LANGUAGE_SPANISH;
    default:
        return VS_LANGUAGE_ENGLISH;
    }
}

/* LoadPlayerNameVS: reads the MBUserInfo name of the player in gVsNamePlayerSlot and
 * translates each character through the two code tables into the message buffer; callers
 * are AddNumberVS, DrawGlyphRunVS, MeasureLineVS, DisplayPlayerNameVS and DrawPlayerNameVS
 */
void Message::LoadPlayerNameVS(int arg) {
    MBUserInfo *p;
    int i;
    int j;
    u8 *out;
    int n;
    u16 val;
    p = Link_GetPlayerProfile(gVsNamePlayerSlot);
    i = 0;
    gVsPlayerNameLength = p->nameLength;
    n = gVsPlayerNameLength;
    if (n <= 0) {
        return;
    }
    out = gVsPlayerNameGlyphs;
    do {
        val = p->name[i];
        j = 0;
        while (CharDiffers(sJapaneseGlyphToUnicode[j], val) && CharDiffers(sLatinGlyphToUnicode[j], val) &&
               j < MSG_NUM_GLYPH_CODES) {
            j++;
        }

        if (j == MSG_NUM_GLYPH_CODES) {
            *out = MSG_CHAR_UNKNOWN;
        } else {
            *out = j;
        }
        if (arg >= 0) {
            if (arg == 0) {
                gVsMsgLineWidth += sSmallFontGlyphWidths[*out];
            } else {
                gVsMsgLineWidth += sLargeFontGlyphWidths[*out];
            }
            gVsMsgCharCount += 1;
        }
        i++;
        out++;
    } while (i < n);
}

void Message::AddChoiceVS() {
    struct S {
        u8 b[8]; /* the text code: escape, length, command, then its arguments */
    };
    struct S *p = (struct S *)gVsMsgTextCursor;
    u16 v = p->b[4] | (p->b[3] << 8); /* its first argument: bytes 3-4, high byte first */
    u8 idx;
    switch (v) {
    case 0:
        gVsMsgChoiceLine = gVsMsgLineIndex;
        break;
    case 1:
        idx = gVsMsgChoiceIndex;
        gVsMsgChoiceIndex = idx + 1;
        gVsMsgChoicePositions[idx] = gVsMsgCharCount;
        AddCharVS(MSG_CHAR_SPACER);
        gVsMsgChoiceMode = MSG_CHOICE_MODE_ROW;
        break;
    case MSG_CHOICE_MODE_3:
        idx = gVsMsgChoiceIndex;
        gVsMsgChoiceIndex = idx + 1;
        gVsMsgChoicePositions[idx] = gVsMsgLineIndex;
        AddCharVS(MSG_CHAR_SPACER);
        gVsMsgChoiceMode = MSG_CHOICE_MODE_3;
        break;
    case MSG_CHOICE_MODE_COLUMN:
        idx = gVsMsgChoiceIndex;
        gVsMsgChoiceIndex = idx + 1;
        gVsMsgChoicePositions[idx] = gVsMsgLineIndex;
        AddCharVS(MSG_CHAR_SPACER);
        gVsMsgChoiceMode = MSG_CHOICE_MODE_COLUMN;
        break;
    }
}

void Message::AddNumberVS(void) {
    u8 *g;
    int mode;
    int sub;
    int num;
    int seen;
    int i;
    int q;
    int cnt;
    int n2;
    g = gVsMsgTextCursor;
    mode = (u16)(g[4] | (g[3] << 8)); /* the code's first argument: bytes 3-4, high byte first */
    switch (mode) {
    case 0:
        sub = g[5]; /* what is counted (MSG_NUMBER_*) */
        num = 0;
        seen = num;
        cnt = g[6]; /* the count the stars are taken from */
        switch (sub) {
        case 0:
            num = (u8)(cnt - NumStars());
            break;
        case 1:
            num = (u8)NumRabbitsCaught();
            break;
        }
        for (i = 0; i < MSG_NUMBER_DIGITS; i++) {
            q = num / sVsDecimalPlaceValues[i];
            if (q != 0 || seen != 0 || i == MSG_NUMBER_DIGITS - 1) {
                Message::AddCharVS(sVsDigitGlyphs[q]);
                seen = 1;
            }
            num = (u8)(num % sVsDecimalPlaceValues[i]);
        }
        break;
    case 1:
        LoadPlayerNameVS(-1);
        n2 = 0;
        if ((int)gVsPlayerNameLength > 0) {
            u8 *pp = gVsPlayerNameGlyphs;
            do {
                Message::AddCharVS(*pp);
                n2++;
                pp++;
            } while (n2 < gVsPlayerNameLength);
        }
        break;
    }
}

void Message::AddCharPairVS() {
    struct MsgTextChar *state = (struct MsgTextChar *)gVsMsgTextCursor;
    u16 idx = state->indexLo | (state->indexHi << 8);
    AddCharVS(sVsStarGlyphPairs[idx]);
    AddCharVS((u8)(sVsStarGlyphPairs[idx] + 1));
}

/* opt_common_subs stays off: the ROM re-reads every mask and row word per use
 * and spills the scaled row indices, a CSE-off recompute no spelling reaches.
 * Re-measured (#821 r17): without the bracket it is 0x23c against 0x2b0, the
 * same with the row indices assigned inside the subscripts. */
#pragma push
/* Kept (#821 r79): rolled k loops over the four words and a u32 *src row pointer are 0x1ec and
   0x22c against 0x2b0. */
#pragma opt_common_subs off
void Message::ScrollTextVS(void) {
    int cnt;
    int i;
    int j;
    u32 *base;

    base = (u32 *)((int)G2_GetBG3CharPtr() + MSG_GLYPH_CHAR_OFFSET);

    for (i = 0; i < (cnt = ((MessageEntry *)gVsCurrentMsgEntry)->lineCount * 2); i++) {
        for (j = 0; j < gVsMsgLineTiles; j++) {
            /* scroll the tile up four pixel rows (4 bytes per 4bpp row) */
            MI_CpuCopy32(base + MSG_SCROLL_ROWS, base, MSG_SCROLL_ROWS * sizeof(u32));
            if (i == ((MessageEntry *)gVsCurrentMsgEntry)->lineCount * 2 - 1) {
                base[MSG_SCROLL_ROWS + 0] = 0;
                base[MSG_SCROLL_ROWS + 1] = 0;
                base[MSG_SCROLL_ROWS + 2] = 0; /* clear the vacated rows */
                base[MSG_SCROLL_ROWS + 3] = 0; /* clear the vacated rows */
            } else {
                MI_CpuCopy32(base + gVsMsgLineTiles * MSG_TILE_WORDS, base + MSG_SCROLL_ROWS, MSG_SCROLL_ROWS * sizeof(u32));
            }
            base += MSG_TILE_WORDS;
        }
    }

    {
        u32 col;
        int rowIdx;
        u8 rem;
        int count;
        int j;
        int blk;
        int wordIdx;
        u8 *inc;
        u32 *dst;
        int i2;
        int i3;

        dst = (u32 *)((int)G2_GetBG3CharPtr() + ((gVsMsgLineTiles * (cnt - 1) + MSG_GLYPH_FIRST_TILE) << 5) + MSG_SCROLL_ROWS * sizeof(u32));
        col = gVsMsgLineIndent;
        count = gVsMsgCharCount;

        j = 0;
        if (count > 0) {
            rowIdx = gVsMsgScrollStep;
            inc = gVsMsgCharWidths;
            do {
                u32 *q;
                rem = col & MSG_TILE_PX_MASK;
                blk = col >> 3;
                wordIdx = blk << 3;
                q = &dst[wordIdx];
                q[0] |= sVsGlyphRowHighMasks[rem] & gVsMsgGlyphBuffer[rowIdx + 0];
                q[1] |= sVsGlyphRowHighMasks[rem] & gVsMsgGlyphBuffer[rowIdx + 1];
                i2 = rowIdx + 2; /* glyph row 2 */
                q[2] |= sVsGlyphRowHighMasks[rem] & gVsMsgGlyphBuffer[i2]; /* glyph row 2 */
                i3 = rowIdx + 3; /* glyph row 3 */
                q[3] |= sVsGlyphRowHighMasks[rem] & gVsMsgGlyphBuffer[i3]; /* glyph row 3 */
                if (rem != 0) {
                    /* the next tile's first four rows (8 words on) */
                    q[MSG_TILE_WORDS + 0] = sVsGlyphRowLowMasks[rem] & gVsMsgGlyphBuffer[rowIdx + 0];
                    q[MSG_TILE_WORDS + 1] = sVsGlyphRowLowMasks[rem] & gVsMsgGlyphBuffer[rowIdx + 1];
                    q[MSG_TILE_WORDS + 2] = sVsGlyphRowLowMasks[rem] & gVsMsgGlyphBuffer[i2]; /* glyph row 2 */
                    q[MSG_TILE_WORDS + 3] = sVsGlyphRowLowMasks[rem] & gVsMsgGlyphBuffer[i3]; /* glyph row 3 */
                }
                col = (u8)(col + *inc);
                rowIdx += MSG_GLYPH_HEIGHT;
                inc++;
                j++;
            } while (j < count);
        }
    }

    gVsMsgScrollStep += MSG_SCROLL_ROWS - 1; /* UpdateVS adds the last one */
}
#pragma pop

/* BlitGlyphVS: copies one 8x16 glyph c from the font buffer into BG2, sub BG0 or BG3 char
 * memory (by screen) at pixel column x, shifting when x is not tile-aligned; VS twin of
 * DrawGlyphRun's inner blit
 */
void Message::BlitGlyphVS(int screen, int c, u32 x, void *buf) {
    u32 *chr;
    int pitch;
    if (screen == 1)
        chr = (u32 *)((char *)G2_GetBG2CharPtr() + ((gVsMsgBg2NextTile + MSG_GLYPH_SECOND_BLOCK_TILE + (x >> 3)) << 5));
    else if (screen == 0)
        chr = (u32 *)((char *)G2S_GetBG0CharPtr() + ((gVsMsgLineTiles + MSG_GLYPH_FIRST_TILE + (x >> 3)) << 5));
    else
        chr = (u32 *)((char *)G2_GetBG3CharPtr() + ((gVsMsgLineTiles + MSG_GLYPH_FIRST_TILE + (x >> 3)) << 5));

    if ((x & MSG_LARGE_FONT_COL_MASK) == 0) {
        MI_CpuCopy32((char *)buf + ((((c & MSG_LARGE_FONT_COL_MASK) << 1) + ((c & MSG_LARGE_FONT_ROW_MASK) << 2)) << 5), chr, MSG_TILE_PAIR_BYTES);
        pitch = MSG_PX_TO_TILES(gVsMsgLineWidth);
        MI_CpuCopy32((char *)buf + (((c & MSG_LARGE_FONT_COL_MASK) + (((c & MSG_LARGE_FONT_ROW_MASK) << 1) + MSG_FONT_SHEET_COLUMNS / 2)) << 6),
                     (chr + pitch * MSG_TILE_WORDS), MSG_TILE_PAIR_BYTES);
    } else {
        int lo;
        int hi;
        u32 *src;
        int m;
        u32 *src2;
        int idx;
        int i;
        short rem;
        short n;
        int stride;
        int k;
        int sh;
        int rsh;
        lo = c & MSG_LARGE_FONT_COL_MASK;
        hi = c & MSG_LARGE_FONT_ROW_MASK;
        src = (u32 *)((char *)buf + (((lo << 1) + (hi << 2)) << 5));
        src2 = src + MSG_TILE_WORDS;
        n = (int)sLargeFontGlyphWidths[c];
        i = 0;
        stride = (MSG_PX_TO_TILES(gVsMsgLineWidth)) << 3;
        m = x & MSG_TILE_PX_MASK;
        sh = m << 2;
        k = MSG_TILE_PX - m;
        rsh = k << 2;
        for (; i < MSG_GLYPH_HEIGHT; i++) {
            idx = (i >> 3) * stride + (i & MSG_TILE_PX_MASK);
            chr[idx] |= *src << sh;
            rem = n;
            rem -= k;
            if (rem > 0) {
                (chr + idx)[MSG_TILE_WORDS] = (*src >> rsh) | (*src2 << sh);
                rem = rem - MSG_TILE_PX;
            }
            if (rem > 0)
                *(u32 *)((char *)chr + (idx << 2) + MSG_TILE_PAIR_BYTES) = *src2 >> rsh;
            src += 1;
            src2 += 1;
            if (i == MSG_TILE_PX_MASK) {
                src += MSG_FONT_SHEET_COLUMNS * MSG_TILE_WORDS - MSG_TILE_WORDS;
                src2 += MSG_FONT_SHEET_COLUMNS * MSG_TILE_WORDS - MSG_TILE_WORDS;
            }
        }
    }
}

/* DrawGlyphRunVS: the VS twin of DrawGlyphRun: the same 0xfd/0xfe/0xff walk over
 * gVsMsgTextCursor; callers are both halves of DrawCenteredLinesVS
 */
void Message::DrawGlyphRunVS(int sl) {
    int base;
    int acc;
    int m;
    int z;
    int i;
    u8 *cmd;
    u8 op;

    acc = gVsMsgLineIndent;
    base = (int)G2_GetBG3CharPtr() + MSG_LARGE_FONT_CHAR_OFFSET;
    m = -1;
    z = 0;

    for (;;) {
        cmd = gVsMsgTextCursor;
        op = cmd[0];
        switch (op) {
        case MSG_CODE_LINE_END:
            return;
        case MSG_CODE_ESCAPE: {
            int param = cmd[2];
            int val;
            gVsMsgTextCodeIndex = param;
            val = (u16)(cmd[4] | (cmd[3] << 8)); /* the code's first argument: bytes 3-4 */
            if (param == 1 && val == 1) {
                LoadPlayerNameVS(m);
                i = z;
                if (i < gVsPlayerNameLength) {
                    u8 *p = gVsPlayerNameGlyphs;
                    do {
                        BlitGlyphVS(sl, *p, acc, (void *)base);
                        acc = (u8)(acc + sLargeFontGlyphWidths[*p]);
                        p++;
                        i++;
                    } while (i < gVsPlayerNameLength);
                }
            }
            gVsMsgTextCursor = gVsMsgTextCursor + gVsMsgTextCursor[1];
            break;
        }
        case MSG_CODE_END:
            return;
        default:
            BlitGlyphVS(sl, op, acc, (void *)base);
            acc = (u8)(acc + sLargeFontGlyphWidths[op]);
            gVsMsgTextCursor = gVsMsgTextCursor + 1;
            break;
        }
    }
}

void Message::DrawLineVS(int n) {
    u32 *dst;
    int i;
    u32 col;
    int j;
    int col0;
    int skip;
    int count;
    int blk;
    int wordIdx;
    u8 rem;

    if (gVsMsgDrawOnSubBg0 != 0)
        dst = (u32 *)((char *)G2S_GetBG0CharPtr() +
                      (((gVsMsgDrawnLines * gVsMsgLineTiles << 1) + MSG_GLYPH_FIRST_TILE) << 5));
    else
        dst = (u32 *)((char *)G2_GetBG3CharPtr() +
                      (((gVsMsgDrawnLines * gVsMsgLineTiles << 1) + MSG_GLYPH_FIRST_TILE) << 5));

    skip = (n - 1) << 5;
    col0 = gVsMsgLineIndent;
    count = gVsMsgCharCount;
    col = col0;

    for (i = 0; i < MSG_GLYPH_HEIGHT; i++) {
        for (j = 0; j < count; j++) {
            blk = col >> 3;
            wordIdx = blk << 3;
            rem = col & MSG_TILE_PX_MASK;
            dst[wordIdx] = (sVsGlyphRowHighMasks[rem] & gVsMsgGlyphBuffer[i + j * MSG_GLYPH_HEIGHT]) | dst[wordIdx];
            if (rem != 0)
                (&dst[wordIdx])[MSG_TILE_WORDS] =
                    sVsGlyphRowLowMasks[rem] & *(u32 *)((char *)gVsMsgGlyphBuffer + ((i + j * MSG_GLYPH_HEIGHT) << 2));
            col = (u8)(col + gVsMsgCharWidths[j]);
        }
        dst++;
        if (i == MSG_TILE_PX_MASK)
            dst = (u32 *)((char *)dst + skip);
        col = col0;
    }
    gVsMsgDrawnLines++;
}

void Message::AddCharVS(u8 c) {
    int i;
    int *ip;
    unsigned int word;
    unsigned int masked;
    int mask;
    int sh;
    sh = gVsLoadedFontKind;
    if (sh == MSG_FONT_KIND_MAIN_BG1) {
        ip = (int *)(((char *)gVsMsgFontWorkBuffer) + (((c & MSG_FONT_COL_MASK) + ((c & MSG_FONT_ROW_MASK) << 1)) << 5));
    } else if (sh == MSG_FONT_KIND_SUB_BG1) {
        ip = (int *)(((char *)G2S_GetBG1CharPtr()) + (((c & MSG_FONT_COL_MASK) + ((c & MSG_FONT_ROW_MASK) << 1)) << 5));
    } else {
        ip = (int *)(((char *)G2_GetBG3CharPtr()) + (((c & MSG_FONT_COL_MASK) + ((c & MSG_FONT_ROW_MASK) << 1)) << 5));
    }
    mask = sVsTextColorMasks[gVsMsgBoxStyle];
    sh = gVsMsgPenXInTile;
    for (i = 0; i < MSG_GLYPH_HEIGHT; i++) {
        word = *(ip++);
        masked = word;
        masked = masked & mask;
        if (sh != 0) {
            masked = (masked >> ((MSG_TILE_PX - sh) << 2)) | (masked << (sh << 2));
            gVsMsgGlyphBuffer[gVsMsgGlyphCount] = masked;
        } else {
            gVsMsgGlyphBuffer[gVsMsgGlyphCount] = masked;
        }
        if (i == MSG_TILE_PX_MASK) {
            ip += MSG_FONT_SHEET_COLUMNS * MSG_TILE_WORDS - MSG_TILE_WORDS;
        }
        gVsMsgGlyphCount = gVsMsgGlyphCount + 1;
    }

    {
        unsigned char width = sSmallFontGlyphWidths[c];
        gVsMsgPenXInTile = (sh + width) & MSG_TILE_PX_MASK;
        gVsMsgCharWidths[gVsMsgCharCount] = width;
        gVsMsgLineWidth = gVsMsgLineWidth + width;
        gVsMsgCharCount = gVsMsgCharCount + 1;
    }
}

void Message::MeasureLineVS(void *arg) {
    int i;
    u8 *base;
    u8 cmd;
    u8 *entry;
    u32 type;
    u16 v;

    gVsMsgCharCount = 0;
    gVsMsgLineWidth = 0;
    i = 0;

    for (;;) {
        base = gVsMsgTextCursor;
        cmd = base[i];
        switch (cmd) {
        case MSG_CODE_END:
            gVsMsgState = MSG_STATE_WAIT_CLOSE;
            return;
        case MSG_CODE_ESCAPE:
            entry = base + i;
            type = entry[2];
            gVsMsgTextCodeIndex = type;
            v = entry[4] | (entry[3] << 8); /* the code's first argument: bytes 3-4 */
            if (type == 1 && v == 1)
                LoadPlayerNameVS((int)arg);
            entry = gVsMsgTextCursor + i;
            i += entry[1];
            break;
        case MSG_CODE_LINE_END:
            gVsMsgState = MSG_STATE_DRAW_LINE;
            return;
        default:
            if (arg == 0)
                gVsMsgLineWidth += sSmallFontGlyphWidths[cmd];
            else
                gVsMsgLineWidth += sLargeFontGlyphWidths[cmd];
            i += 1;
            gVsMsgCharCount += 1;
            break;
        }
    }
}

void Message::LayoutLineVS() {
    int flag;
    u8 *p;
    u8 op;
    u8 m;

    gVsMsgPenXInTile = gVsMsgLineIndent & MSG_TILE_PX_MASK;
    flag = 0;
    if (gVsMsgAppendToLine == 0) {
        volatile int zero = 0;
        gVsMsgGlyphCount = 0;
        gVsMsgCharCount = 0;
        gVsMsgLineWidth = 0;
        MI_CpuFill32(gVsMsgGlyphBuffer, zero, sizeof(gVsMsgGlyphBuffer));
    }

    for (;;) {
        p = gVsMsgTextCursor;
        op = *p;
        switch (op) {
        case MSG_CODE_END:
            if (flag != 0) {
                if (gVsMsgPageScrolls == 0) {
                    gVsMsgState = MSG_STATE_DRAW_LINE;
                } else {
                    gVsMsgState = MSG_STATE_SCROLL;
                    gVsMsgScrollStep = 0;
                }
                gVsMsgLineIndex++;
                return;
            } else {
                if (gVsMsgPageScrolls != 0) {
                    u8 *s = (u8 *)gVsCurrentMsgEntry;
                    u8 cc = gVsMsgLineIndex;
                    if (cc < ((MessageEntry *)s)->lineCount) {
                        gVsMsgLineIndex = cc + 1;
                        gVsMsgScrollStep = 0;
                        gVsMsgState = MSG_STATE_SCROLL;
                        flag = 0;
                        return;
                    }
                    m = gVsMsgChoiceMode;
                    if (m == MSG_CHOICE_MODE_ROW) {
                        gVsMsgState = MSG_STATE_CHOICE_ROW;
                        gVsMsgChoiceIndex = 0;
                    } else if (m == MSG_CHOICE_MODE_3) {
                        gVsMsgState = MSG_STATE_CHOICE_3;
                        gVsMsgChoiceIndex = 0;
                    } else if (m == MSG_CHOICE_MODE_COLUMN) {
                        gVsMsgState = MSG_STATE_CHOICE_COLUMN;
                        gVsMsgChoiceIndex = 0;
                    } else {
                        gVsMsgState = MSG_STATE_WAIT_CLOSE;
                    }
                    return;
                } else {
                    m = gVsMsgChoiceMode;
                    if (m == MSG_CHOICE_MODE_ROW) {
                        gVsMsgState = MSG_STATE_CHOICE_ROW;
                        gVsMsgChoiceIndex = 0;
                    } else if (m == MSG_CHOICE_MODE_3) {
                        gVsMsgState = MSG_STATE_CHOICE_3;
                        gVsMsgChoiceIndex = 0;
                    } else if (m == MSG_CHOICE_MODE_COLUMN) {
                        gVsMsgState = MSG_STATE_CHOICE_COLUMN;
                        gVsMsgChoiceIndex = 0;
                    } else {
                        gVsMsgState = MSG_STATE_WAIT_CLOSE;
                    }
                    return;
                }
            }
        case MSG_CODE_ESCAPE: {
            u8 idx = p[2];
            gVsMsgTextCodeIndex = idx;
            (MSG_GEN_TEXT_FUNCS_VS + idx)[-1]();
            p = gVsMsgTextCursor;
            gVsMsgTextCursor = p + p[1];
            break;
        }
        case MSG_CODE_LINE_END:
            if (gVsMsgPageScrolls != 0) {
                u8 *s = (u8 *)gVsCurrentMsgEntry;
                u8 cc = gVsMsgLineIndex;
                if (cc != ((MessageEntry *)s)->lineCount) {
                    gVsMsgLineIndex = cc + 1;
                    gVsMsgState = MSG_STATE_SCROLL;
                    gVsMsgScrollStep = 0;
                    if (gVsMsgLineIndex != ((MessageEntry *)s)->lineCount)
                        gVsMsgTextCursor = p + 1;
                } else {
                    gVsMsgState = MSG_STATE_WAIT_PAGE;
                }
                return;
            } else {
                u8 *s = (u8 *)gVsCurrentMsgEntry;
                u8 cc = gVsMsgLineIndex;
                if (cc != ((MessageEntry *)s)->lineCount) {
                    gVsMsgLineIndex = cc + 1;
                    if (gVsMsgLineIndex != ((MessageEntry *)s)->lineCount)
                        gVsMsgTextCursor = p + 1;
                    gVsMsgState = MSG_STATE_DRAW_LINE;
                } else {
                    gVsMsgState = MSG_STATE_WAIT_PAGE;
                }
                return;
            }
        default:
            AddCharVS(op);
            gVsMsgTextCursor++;
            flag = 1;
            break;
        }
    }
}

int Message::UpdateWindowVS(void) {
    if (gVsMsgClosing == 0) {
        if (gVsMsgBoxWinLeft > gVsMsgBoxLeft && gVsMsgBoxWinTop > gVsMsgBoxTop) {
            int t;
            s16 v;
            int mask;

            gVsMsgOpenAnimStep++;
            t = gVsMsgOpenAnimStep * (gVsMsgBoxCenterX - gVsMsgBoxLeft + 1);
            t = gVsMsgBoxCenterX - t / 8;
            v = t;
            if (v < 0)
                gVsMsgBoxWinLeft = 0;
            else
                gVsMsgBoxWinLeft = t;
            t = gVsMsgOpenAnimStep * (gVsMsgBoxCenterY - gVsMsgBoxTop + 1);
            gVsMsgBoxWinTop = gVsMsgBoxCenterY - t / 8;
            mask = 0;
            if (gVsMsgBoxWinLeft <= gVsMsgBoxLeft) {
                gVsMsgBoxWinLeft = gVsMsgBoxLeft;
                mask = MSG_OPEN_LEFT_ARRIVED;
            }
            if (gVsMsgBoxWinTop <= gVsMsgBoxTop) {
                mask |= MSG_OPEN_TOP_ARRIVED;
                gVsMsgBoxWinTop = gVsMsgBoxTop;
            }
            if (mask == (MSG_OPEN_LEFT_ARRIVED | MSG_OPEN_TOP_ARRIVED))
                gVsMsgState = gVsMsgStateAfterOpen;

            if (gVsLoadedFontKind != 0) {
                G2S_SetWnd0Position(gVsMsgBoxWinLeft, gVsMsgBoxWinTop,
                                    gVsMsgBoxCenterX * 2 - gVsMsgBoxWinLeft + 1,
                                    gVsMsgBoxCenterY * 2 - gVsMsgBoxWinTop + 1);
            } else {
                G2_SetWnd0Position(gVsMsgBoxWinLeft, gVsMsgBoxWinTop,
                                   gVsMsgBoxCenterX * 2 - gVsMsgBoxWinLeft + 1,
                                   gVsMsgBoxCenterY * 2 - gVsMsgBoxWinTop + 1);
            }
            return 0;
        }
        return 1;
    }

    if (gVsMsgBoxWinLeft < gVsMsgBoxCenterX && gVsMsgBoxWinTop < gVsMsgBoxCenterY) {
        int t;
        int t2;

        gVsMsgOpenAnimStep--;
        t = gVsMsgOpenAnimStep * (gVsMsgBoxCenterX - gVsMsgBoxLeft + 1);
        t2 = gVsMsgOpenAnimStep * (gVsMsgBoxCenterY - gVsMsgBoxTop + 1);
        gVsMsgBoxWinLeft = gVsMsgBoxCenterX - t / 8;
        gVsMsgBoxWinTop = gVsMsgBoxCenterY - t2 / 8;
        gVsMsgBoxWinLeft += MSG_BOX_CLOSE_STEP_X;
        gVsMsgBoxWinTop += MSG_BOX_CLOSE_STEP_Y;
        if (gVsMsgBoxWinLeft >= gVsMsgBoxCenterX)
            gVsMsgBoxWinLeft = gVsMsgBoxCenterX;
        if (gVsMsgBoxWinTop >= gVsMsgBoxCenterY)
            gVsMsgBoxWinTop = gVsMsgBoxCenterY;

        if (gVsLoadedFontKind != 0) {
            G2S_SetWnd0Position(gVsMsgBoxWinLeft, gVsMsgBoxWinTop, gVsMsgBoxCenterX * 2 - gVsMsgBoxWinLeft + 1,
                                gVsMsgBoxCenterY * 2 - gVsMsgBoxWinTop + 1);
        } else {
            G2_SetWnd0Position(gVsMsgBoxWinLeft, gVsMsgBoxWinTop, gVsMsgBoxCenterX * 2 - gVsMsgBoxWinLeft + 1,
                               gVsMsgBoxCenterY * 2 - gVsMsgBoxWinTop + 1);
        }
        return 0;
    }

    gVsMsgBoxOpen = 0;
    gVsMsgClosing = 0;
    if (gVsLoadedFontKind != 0) {
        gSubScreenLayers &= ~DISPLAY_LAYER_BG1;
        GXS_SetVisiblePlane(gSubScreenLayers);
        G2S_BlendNone();
        G2S_SetWnd0InsidePlane(GX_WND_PLANEMASK_NONE, 0);
        G2S_SetWndOutsidePlane(GX_WND_PLANEMASK_NONE, 0);
        GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    } else {
        gMainScreenLayers &= ~DISPLAY_LAYER_BG3;
        GX_SetVisiblePlane(gMainScreenLayers);
        G2_BlendNone();
        G2_SetWnd0InsidePlane(GX_WND_PLANEMASK_NONE, 0);
        G2_SetWndOutsidePlane(GX_WND_PLANEMASK_NONE, 0);
        GX_SetVisibleWnd(GX_WNDMASK_NONE);
    }
    return 0;
}

void Message::UpdateVS(void) {
    switch (gVsMsgState) {
    case MSG_STATE_IDLE:
    case MSG_STATE_WAIT_CLOSE:
        break;
    case MSG_STATE_LAYOUT: {
        gVsMsgLineIndent = 0;
        Message::LayoutLineVS();
        return;
    }
    case MSG_STATE_DRAW_LINE: {
        DrawLineVS(gVsMsgLineTiles);
        gVsMsgState = MSG_STATE_LAYOUT;
        return;
    }
    case MSG_STATE_SCROLL: {
        gVsMsgLineIndent = 0;
        ScrollTextVS();
        gVsMsgScrollStep += 1;
        if (gVsMsgScrollStep != MSG_GLYPH_HEIGHT) {
            return;
        }
        gVsMsgState = MSG_STATE_LAYOUT;
        gVsMsgLineIndent = 0;
        Message::LayoutLineVS();
        return;
    }
    case MSG_STATE_CHOICE_ROW: {
        s16 t;
        if (IsButtonInputValid() != 0) {
            gVsMsgChoiceResult = gVsMsgChoiceIndex + 1;
            gVsMsgClosing = 1;
            return;
        }
        t = gControllerInputs[gActivePlayerSlot].nx;
        if (t > MSG_STICK_THRESHOLD) {
            gVsMsgChoiceIndex = 1;
        } else if (t < -MSG_STICK_THRESHOLD) {
            gVsMsgChoiceIndex = 0;
        } else if (gSaveBlock.file.controllerMode == 0 &&
                   (gPadDataPressed[gActivePlayerSlot * 2] & (PAD_KEY_RIGHT | PAD_KEY_LEFT))) {
            gVsMsgChoiceIndex ^= 1;
        }
        {
            int r5 = gVsMsgChoicePositions[gVsMsgChoiceIndex] * MSG_VS_CHOICE_CHAR_PX + gVsMsgBoxLeft + MSG_CURSOR_OFFSET_X;
            int r4 = gVsMsgBoxTop + (gVsMsgChoiceLine * MSG_CHOICE_LINE_PX) + MSG_CURSOR_OFFSET_Y;
            if (gGlobalTimer & (MSG_CURSOR_BLINK_FRAMES / gFrameStep)) {
                OAM::Render(0, &gMessageChoiceCursorBlink, r5, r4, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
            } else {
                OAM::Render(0, &gMessageChoiceCursor, r5, r4, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
            }
            return;
        }
    }
    case MSG_STATE_CHOICE_COLUMN: {
        s16 t;
        if (IsButtonInputValid() != 0) {
            gVsMsgChoiceResult = gVsMsgChoiceIndex + 1;
            gVsMsgClosing = 1;
            return;
        }
        t = gControllerInputs[gActivePlayerSlot].ny;
        if (t > MSG_STICK_THRESHOLD) {
            gVsMsgChoiceIndex = 1;
        } else if (t < -MSG_STICK_THRESHOLD) {
            gVsMsgChoiceIndex = 0;
        } else if (gSaveBlock.file.controllerMode == 0 &&
                   (gPadDataPressed[gActivePlayerSlot * 2] & (PAD_KEY_UP | PAD_KEY_DOWN))) {
            gVsMsgChoiceIndex ^= 1;
        }
        {
            int r5 = gVsMsgBoxLeft + MSG_CURSOR_OFFSET_X;
            int r4 = gVsMsgBoxTop + (gVsMsgChoicePositions[gVsMsgChoiceIndex] * MSG_CHOICE_LINE_PX) + MSG_CURSOR_OFFSET_Y;
            if (gGlobalTimer & (MSG_CURSOR_BLINK_FRAMES / gFrameStep)) {
                OAM::Render(0, &gMessageChoiceCursorBlink, r5, r4, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
            } else {
                OAM::Render(0, &gMessageChoiceCursor, r5, r4, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
            }
            return;
        }
    }
    case MSG_STATE_CHOICE_3: {
        int hasf1;
        int idx;
        u8 f0;
        if (IsButtonInputValid() != 0) {
            gVsMsgChoiceResult = gVsMsgChoiceIndex + 1;
            gVsMsgClosing = 1;
            return;
        }
        idx = gActivePlayerSlot;
        hasf1 = 0;
        f0 = gTouchInfo[idx].held;
        if (f0 != 0) {
            if (gTouchInfo[idx].edge != 0) {
                hasf1 = 1;
            }
        }
        if (hasf1 != 0) {
            gVsMsgChoiceTouchAnchorY = gTouchInfo[idx].y;
            gVsMsgChoiceTouchAnchorY -= (s16)(gVsMsgChoiceIndex * 8);
        } else if (f0 != 0) {
            s16 debval = gTouchInfo[idx].y;
            gVsMsgChoiceTouchDragY = debval - gVsMsgChoiceTouchAnchorY;
            if (gVsMsgChoiceTouchDragY > MSG_TOUCH_DRAG_MAX) {
                gVsMsgChoiceTouchDragY = MSG_TOUCH_DRAG_MAX;
                gVsMsgChoiceTouchAnchorY = debval - MSG_TOUCH_DRAG_MAX;
            } else if (gVsMsgChoiceTouchDragY < 0) {
                gVsMsgChoiceTouchDragY = 0;
                gVsMsgChoiceTouchAnchorY = debval;
            }
            switch (gVsMsgChoiceIndex) {
            case 0:
                if (gVsMsgChoiceTouchDragY > 0 && gVsMsgChoiceTouchDragY >= MSG_TOUCH_STEP_PX) {
                    gVsMsgChoiceIndex += 1;
                }
                break;
            case 1:
                if (gVsMsgChoiceTouchDragY > 0) {
                    if (gVsMsgChoiceTouchDragY >= MSG_TOUCH_DRAG_MAX) {
                        gVsMsgChoiceIndex += 1;
                    } else if (gVsMsgChoiceTouchDragY <= 6) { /* dragged back up: the previous choice */
                        gVsMsgChoiceIndex -= 1;
                    }
                }
                break;
            case 2: /* the third choice */
                if (gVsMsgChoiceTouchDragY > 0 && gVsMsgChoiceTouchDragY <= 14) { /* dragged back up from the last choice */
                    gVsMsgChoiceIndex -= 1;
                }
                break;
            }
        } else if (gSaveBlock.file.controllerMode == 0) {
            u16 mask = gPadDataPressed[idx * 2];
            if (mask & (PAD_KEY_UP | PAD_KEY_DOWN)) {
                u8 target = (mask & PAD_KEY_UP) ? 0 : 2; /* the first or the third choice */
                if (gVsMsgChoiceIndex != target) {
                    if (target != 0) {
                        gVsMsgChoiceIndex += 1;
                    } else {
                        gVsMsgChoiceIndex -= 1;
                    }
                }
            }
        }
        {
            int r5 = gVsMsgBoxLeft + MSG_CURSOR_OFFSET_X;
            int r4 = gVsMsgBoxTop + (gVsMsgChoicePositions[gVsMsgChoiceIndex] * MSG_CHOICE_LINE_PX) + MSG_CURSOR_OFFSET_Y;
            if (gGlobalTimer & (MSG_CURSOR_BLINK_FRAMES / gFrameStep)) {
                OAM::Render(0, &gMessageChoiceCursorBlink, r5, r4, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
            } else {
                OAM::Render(0, &gMessageChoiceCursor, r5, r4, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
            }
            return;
        }
    }
    case MSG_STATE_WAIT_PAGE: {
        if ((gSaveBlock.file.flags2 & FILE_FLAGS2_INTRO_DONE) && IsButtonInputValid() != 0) {
            gVsMsgTextCursor += 1;
            gVsMsgPageScrolls = 1;
            gVsMsgLineIndex = 0;
            gVsMsgState = MSG_STATE_LAYOUT;
        }
        if (!(gSaveBlock.file.flags2 & FILE_FLAGS2_INTRO_DONE)) {
            return;
        }
        {
            int r5 = ((gVsMsgBoxCenterX * 2) - MSG_WAIT_MARKER_INSET_X) - gVsMsgBoxLeft;
            int r4 = ((gVsMsgBoxCenterY * 2) + MSG_WAIT_MARKER_OFFSET_Y) - gVsMsgBoxTop;
            if (!(gGlobalTimer & (MSG_CURSOR_BLINK_FRAMES / gFrameStep))) {
                return;
            }
            if (gVsMsgBoxStyle != 0) {
                OAM::Render(0, &gMessageWaitMarkerTinted, r5, r4, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
            } else {
                OAM::Render(0, &gMessageWaitMarker, r5, r4, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
            }
            return;
        }
    }
    }
}

/* Splits the VS-mode text blob into the four pointers the renderer
 * reads. The blob's own header carries the offset from its second section to the
 * third, so only three of the four are fixed strides:
 *
 *     +0x00  header      -> gVsMessageBankHeader
 *     +0x20  info section -> gVsMessageInfoSection; its sectionSize is the distance
 *                            to the data section
 *     info + sectionSize -> gVsMessageDataSection
 *     +0x30              -> gVsMessageEntries
 *
 * The intermediate infoSection/dataSection locals are kept because the
 * sectionSize load has to happen after infoSection is formed and before
 * dataSection is stored; collapsing them into one expression reorders the
 * loads. Same shape as Message::SetTextGlobals.
 */
void Message::SetTextGlobalsVS() {
    int bankBase = gVsMessageBankBase;
    int infoSection = bankBase + MSG_BANK_INFO_OFFSET;
    gVsMessageBankHeader = bankBase;
    gVsMessageInfoSection = (int *)infoSection;
    int dataSection = infoSection + ((MessageInfoSection *)infoSection)->sectionSize;
    gVsMessageDataSection = dataSection;
    gVsMessageEntries = bankBase + MSG_BANK_ENTRIES_OFFSET;
}

/* UpdateOpenMessageVS: per-frame hook from dScStage_c::Behavior: while a VS message is
 * open (gVsMsgBoxOpen != 0), UpdateWindowVS and then UpdateVS
 */
void Message::UpdateOpenMessageVS(void) {
    if (gVsMsgBoxOpen == 0)
        return;
    if (UpdateWindowVS() == 0)
        return;
    UpdateVS();
}

/* Sets VS message 0x20, clears main BG3 and draws the message for player a
   (gVsNamePlayerSlot) centred on its row 1. The sole caller,
   dScEntry_c::InitResultResources, passes the round winner TallyRoundWinners
   found (the local player if he won) and clears the layer when there is none. */
void Message::DisplayWinnerTextVS(int a) {
    volatile int li;
    volatile unsigned short ls;
    int idx;
    int p, s;
    int v;
    int i;
    u16 *q;
    int v2;
    int w, n;
    u8 c;
    u8 old94;

    gVsCurrentMsgId = VS_MSG_WINNER;
    gVsMsgBoxOpen = 0;
    ResetGlobalsVS();

    idx = gVsCurrentMsgId;
    v = gVsMessageBankBase;
    gVsMsgDrawOnSubBg0 = 1;
    gVsMsgLineTiles = 0;
    gVsCurrentMsgEntry = (int)((char *)gVsMessageEntries + idx * 8);
    gVsMsgTextCursor = (u8 *)(v + (sizeof(MessageBankHeader) + sizeof(MessageDataSection)) +
                           ((MessageInfoSection *)gVsMessageInfoSection)->sectionSize +
                           ((MessageEntry *)((char *)gVsMessageEntries + idx * 8))->textOffset);

    p = (int)G2_GetBG3CharPtr() + MSG_GLYPH_CHAR_OFFSET;
    li = 0;
    MI_CpuFill32((void *)p, li, MSG_GLYPH_CHAR_SIZE);

    s = (int)G2_GetBG3ScrPtr();
    ls = MSG_BLANK_TILE;
    MI_CpuFill16((void *)s, ls, MSG_SCREEN_SIZE);

    if (a < 0) {
        return;
    }

    gVsNamePlayerSlot = a;
    MeasureLineVS(0);

    w = MSG_SCREEN_WIDTH - gVsMsgLineWidth;
    gVsMsgLineIndent = ((w >> 1) & MSG_TILE_PX_MASK);
    q = (u16 *)G2_GetBG3ScrPtr() + MSG_MAP_POS(1, 0) + (u16)(w / 8 >> 1); /* row 1 */
    c = gVsMsgLineIndent;
    n = (gVsMsgLineWidth + c + MSG_TILE_PX_MASK) >> 3;
    i = 0;
    if (n > 0) {
        v2 = n + MSG_GLYPH_FIRST_TILE;
        do {
            q[i] = (i + MSG_GLYPH_FIRST_TILE);
            (q + i)[MSG_MAP_COLUMNS] = v2;
            v2++;
            i++;
        } while (i < n);
    }

    gVsMsgAppendToLine = 1;
    gVsMsgBoxStyle = 4; /* the text colour mask of the winner's line (sVsTextColorMasks[4]) */
    gVsMsgPenXInTile = c;
    gVsMsgCharCount = 0;
    gVsMsgLineWidth = 0;
    old94 = gVsMsgDrawOnSubBg0;
    gVsMsgDrawOnSubBg0 = 0;
    Message::LayoutLineVS();

    gVsMsgLineWidth = gVsMsgLineWidth + gVsMsgLineIndent;
    DrawLineVS((u8)((gVsMsgLineWidth + MSG_TILE_PX_MASK) >> 3));

    gVsMsgDrawOnSubBg0 = old94;
    gVsMsgBoxStyle = 0;
    gVsMsgBg2NextTile = (((gVsMsgLineWidth + MSG_TILE_PX_MASK) >> 3) << 1);
}

/* DisplayPlayerNameVS: clears sub BG0 and centres the player's name (LoadPlayerNameVS)
 * into a1 tiles at screen offset a0; sole caller is dScEntry_c::EnterResults with the
 * local player's id
 */
void Message::DisplayPlayerNameVS(int a0, int a1, int a2) {
    volatile int li;
    short *scr;
    int base;
    int cnt;
    int acc;
    int i;
    int old;
    unsigned char *p;

    base = (int)G2_GetBG3CharPtr() + MSG_LARGE_FONT_CHAR_OFFSET;
    gVsMsgLineTiles = 0;
    gVsMsgLineWidth = 0;
    gVsNamePlayerSlot = a2;

    {
        int cp = (u32)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET;
        li = 0;
        MI_CpuFill32((void *)(cp + (gVsMsgLineTiles << 5)), li, MSG_MAP_COLUMNS * MSG_TILE_BYTES * 2);
    }
    scr = (short *)((u32)G2S_GetBG0ScrPtr() + a0 * 2);
    LoadPlayerNameVS(1);

    old = gVsMsgLineWidth;
    gVsMsgLineIndent = (((a1 << 3) - old) >> 1) & MSG_TILE_PX_MASK;
    acc = gVsMsgLineIndent;
    cnt = (unsigned char)((a1 - MSG_PX_TO_TILES(old)) >> 1);
    gVsMsgLineWidth = old + acc;
    i = 0;
    if (i < gVsPlayerNameLength) {
        p = gVsPlayerNameGlyphs;
        do {
            BlitGlyphVS(0, *p, acc, (void *)base);
            acc = (u8)(acc + sLargeFontGlyphWidths[*p]);
            p++;
            i++;
        } while (i < gVsPlayerNameLength);
    }

    scr += cnt;
    {
        int j = 0;
        int v2;
        int n = MSG_PX_TO_TILES(gVsMsgLineWidth);
        if (n > 0) {
            v2 = n + MSG_GLYPH_FIRST_TILE;
            do {
                scr[j] = j + MSG_GLYPH_FIRST_TILE;
                (scr + j)[MSG_MAP_COLUMNS] = v2;
                v2++;
                j++;
            } while (j < n);
        }
    }
}

/* ClearTextLayerVS: resets the VS globals and clears the char and screen memory of main
 * BG3 (sub != 0) or sub BG0 (sub == 0)
 */
void Message::ClearTextLayerVS(int sub) {
    gVsMsgBoxOpen = 0;
    ResetGlobalsVS();
    gVsMsgDrawOnSubBg0 = 1;
    gVsMsgLineTiles = 0;

    if (sub != 0) {
        volatile u16 fill;
        volatile s32 v;
        int *dst = (int *)((int)G2_GetBG3CharPtr() + MSG_GLYPH_CHAR_OFFSET);
        v = 0;
        MI_CpuFill32(dst, v, MSG_GLYPH_CHAR_SIZE);
        MI_CpuFill16(G2_GetBG3ScrPtr(), fill = MSG_BLANK_TILE, MSG_SCREEN_SIZE);
    } else {
        volatile u16 fill;
        volatile s32 v;
        int *dst = (int *)((int)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET);
        v = 0;
        MI_CpuFill32(dst, v, MSG_GLYPH_CHAR_SIZE);
        MI_CpuFill16(G2S_GetBG0ScrPtr(), fill = MSG_BLANK_TILE, MSG_SCREEN_SIZE);
    }
}

/* Draws player arg1's name into a 12-tile, two-row strip: on sub BG0 at row
   2 * arg0 + 8 when arg2 is 0 (DisplayRecruitTextVS and
   dScEntry_c::UpdateRecruit fill the recruit list this way), else on main BG3
   at screen offset arg0 (dScEntry_c::InitResultResources, one per listed
   player).
   byte-forced: this function reloads gVsMsgLineTiles at every use;
   decl_common.h spells it plain. The macro expands each use to a deref
   through a cast of its address -- the inner name paints blue and resolves to
   the extern. Measured (#821 r68): without it the function is 0x380 of 0x388. */
/* Kept (#821 r76): a reload pin; no block-copy or type lever (r72-r75) applies to this scalar pin;
   r68: 0x380 of 0x388 without it.
   Kept (#821 r80): getter tried -> a u8 or int accessor on the three reads is 0x380, as plain. */
/* A name is drawn in a strip VS_NAME_STRIP_COLUMNS tiles wide and two tile rows tall. */
#define VS_NAME_STRIP_COLUMNS 12
#define VS_NAME_STRIP_TILES   (VS_NAME_STRIP_COLUMNS * 2)
#define gVsMsgLineTiles (*(u8 *)&gVsMsgLineTiles)
void Message::DrawPlayerNameVS(int arg0, int arg1, int arg2) {
    volatile unsigned short sv0;
    volatile unsigned short sv2;
    volatile int li4;
    volatile int li8;
    volatile int liC;
    u32 t;
    char *d;
    u16 *base;
    u32 x;
    int i;
    int n;
    u8 *p;
    int v1;

    li4 = 0;
    gVsMsgGlyphCount = 0;
    gVsMsgDrawnLines = 1;
    gVsMsgBoxOpen = 0;
    gVsMsgLineWidth = 0;
    gVsMsgCharCount = 0;
    gVsNamePlayerSlot = arg1;

    MI_CpuFill32(gVsMsgGlyphBuffer, li4, sizeof(gVsMsgGlyphBuffer));

    if (arg2 == 0) {
        x = (arg0 * 2 + 8) << 0x15; /* map row 2 * arg0 + 8, as the high half of a 16.16 index */
        gVsMsgDrawOnSubBg0 = 1;
        t = x >> 16;
        d = (char *)((u32)G2S_GetBG0ScrPtr() + (((x >> 16) & 0xffe0) << 1)); /* the map row's first entry, 2 bytes an entry */
        sv0 = MSG_BLANK_TILE;
        MI_CpuFill16(d, sv0, MSG_MAP_COLUMNS * 2 * sizeof(u16)); /* two map rows */
        if (arg1 < 0)
            return;
        LoadPlayerNameVS(0);
        gVsMsgLineIndent = ((MSG_SCREEN_WIDTH - gVsMsgLineWidth) >> 1);
        n = gVsPlayerNameLength;
        gVsMsgPenXInTile = gVsMsgLineIndent & MSG_TILE_PX_MASK;
        gVsMsgLineWidth = 0;
        gVsMsgCharCount = 0;
        i = 0;
        if (n > 0) {
            p = gVsPlayerNameGlyphs;
            do {
                Message::AddCharVS(*p);
                i++;
                p++;
            } while (i < gVsPlayerNameLength);
        }
        gVsMsgLineTiles = (arg0 * VS_NAME_STRIP_TILES + gVsMsgBg2NextTile);
        {
            int cp = (u32)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET;
            int *dst = (int *)(cp + (gVsMsgLineTiles << 5));
            li8 = 0;
            MI_CpuFill32(dst, li8, VS_NAME_STRIP_TILES * MSG_TILE_BYTES);
        }
        base = (u16 *)((u32)G2S_GetBG0ScrPtr() + ((t + (gVsMsgLineIndent >> 3)) << 1));
        {
            u32 ch = gVsMsgLineTiles;
            x = ch + MSG_GLYPH_FIRST_TILE;
            v1 = ch + MSG_GLYPH_FIRST_TILE + VS_NAME_STRIP_COLUMNS;
        }
        i = 0;
        do {
            base[i] = x;
            (base + i)[MSG_MAP_COLUMNS] = v1;
            i++;
            x++;
            v1++;
        } while (i < VS_NAME_STRIP_COLUMNS);
        gVsMsgLineIndent &= MSG_TILE_PX_MASK;
        gVsMsgLineTiles = (gVsMsgLineTiles >> 1);
        gVsMsgDrawnLines = 1;
        DrawLineVS(VS_NAME_STRIP_COLUMNS);
    } else {
        gVsMsgDrawOnSubBg0 = 0;
        d = (char *)G2_GetBG3ScrPtr() + (arg0 << 1);
        sv2 = MSG_BLANK_TILE;
        MI_CpuFill16(d, sv2, MSG_MAP_COLUMNS * 2 * sizeof(u16)); /* two map rows */
        LoadPlayerNameVS(0);
        n = gVsPlayerNameLength;
        gVsMsgLineIndent = 4; /* the main-screen strip's left padding, px */
        gVsMsgPenXInTile = 4; /* the same 4 pixels, in the tile */
        gVsMsgLineWidth = 0;
        gVsMsgCharCount = 0;
        i = 0;
        if (n > 0) {
            p = gVsPlayerNameGlyphs;
            do {
                Message::AddCharVS(*p);
                i++;
                p++;
            } while (i < gVsPlayerNameLength);
        }
        gVsMsgLineTiles = (arg1 * VS_NAME_STRIP_TILES + gVsMsgBg2NextTile);
        {
            int cp = (int)G2_GetBG3CharPtr() + MSG_GLYPH_CHAR_OFFSET;
            int *dst = (int *)(cp + (gVsMsgLineTiles << 5));
            liC = 0;
            MI_CpuFill32(dst, liC, VS_NAME_STRIP_TILES * MSG_TILE_BYTES);
        }
        base = (u16 *)((char *)G2_GetBG3ScrPtr() + ((arg0 + (gVsMsgLineIndent >> 3)) << 1));
        {
            u32 ch = gVsMsgLineTiles;
            x = ch + MSG_GLYPH_FIRST_TILE;
            v1 = ch + MSG_GLYPH_FIRST_TILE + VS_NAME_STRIP_COLUMNS;
        }
        i = 0;
        do {
            base[i] = x;
            (base + i)[MSG_MAP_COLUMNS] = v1;
            i++;
            x++;
            v1++;
        } while (i < VS_NAME_STRIP_COLUMNS);
        gVsMsgLineIndent &= MSG_TILE_PX_MASK;
        gVsMsgLineTiles = (gVsMsgLineTiles >> 1);
        gVsMsgDrawnLines = 1;
        DrawLineVS(VS_NAME_STRIP_COLUMNS);
    }
}
#undef gVsMsgLineTiles

/* DisplayRecruitTextVS: clears sub BG0, draws message 0x18 centred and then player 0's
 * name in the first list row (DrawPlayerNameVS); sole caller is dScEntry_c::EnterRecruit
 */
void Message::DisplayRecruitTextVS(void) {
    volatile unsigned short v;
    volatile int z;
    gVsMsgBoxOpen = 0;
    ResetGlobalsVS();
    gVsMsgDrawOnSubBg0 = 1;
    gVsMsgLineTiles = 0;
    {
        int *dst = (int *)((u32)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET);
        z = 0;
        MI_CpuFill32(dst, z, MSG_GLYPH_CHAR_SIZE);
    }
    {
        char *dst = (char *)G2S_GetBG0ScrPtr();
        v = MSG_BLANK_TILE;
        MI_CpuFill16(dst, v, MSG_SCREEN_SIZE);
    }
    gVsCurrentMsgId = VS_MSG_RECRUIT;
    Message_DrawCenteredLineVS(MSG_MAP_POS(20, 0), MSG_MAP_COLUMNS); /* row 20 */
    gVsMsgBg2NextTile = gVsMsgLineTiles;
    DrawPlayerNameVS(0, 0, 0);
}

/* DisplayMessageVS: sets the VS message id c and clears sub BG0 (0x3000 bytes for messages
 * 0x13 and 0x15, else 0x2000) before drawing it; callers are dScEntry_c's settings-sync,
 * quit, rematch and course-select entries
 */
void Message::DisplayMessageVS(int a, int b, short c, int d) {
    int p, s;
    volatile int li0, li1;
    volatile unsigned short ls0, ls1;
    gVsCurrentMsgId = c;
    gVsMsgBoxOpen = 0;
    ResetGlobalsVS();
    gVsMsgDrawOnSubBg0 = 1;
    gVsMsgLineTiles = 0;
    if (d >= 0)
        gVsNamePlayerSlot = d;
    switch (gVsCurrentMsgId) {
    case VS_MSG_EXTRA_TILES_A:
    case VS_MSG_EXTRA_TILES_B:
        p = (u32)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET;
        li0 = 0;
        MI_CpuFill32((void *)p, li0, MSG_GLYPH_CHAR_SIZE_EXTENDED);
        s = (u32)G2S_GetBG0ScrPtr();
        ls0 = 0x37f; /* the blank tile of this screen's palette-0 map */
        MI_CpuFill16((void *)s, ls0, MSG_SCREEN_SIZE);
        break;
    default:
        p = (u32)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET;
        li1 = 0;
        MI_CpuFill32((void *)p, li1, MSG_GLYPH_CHAR_SIZE);
        s = (u32)G2S_GetBG0ScrPtr();
        ls1 = MSG_BLANK_TILE;
        MI_CpuFill16((void *)s, ls1, MSG_SCREEN_SIZE);
        break;
    }
    DrawCenteredLinesVS(a, b);
}

void Message::DisplayVsExitText(unsigned short n) {
    volatile int li;
    volatile unsigned short ls;
    int p, s;
    gVsCurrentMsgId = n;
    gVsMsgBoxOpen = 0;
    ResetGlobalsVS();
    gVsMsgDrawOnSubBg0 = 1;
    gVsMsgLineTiles = 0;
    gVsMsgBg2NextTile = 0;
    p = (u32)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET;
    li = 0;
    MI_CpuFill32((void *)p, li, MSG_GLYPH_CHAR_SIZE);
    s = (u32)G2S_GetBG0ScrPtr();
    ls = MSG_BLANK_TILE;
    MI_CpuFill16((void *)s, ls, MSG_SCREEN_SIZE);
    Message_DrawCenteredLineVS(MSG_MAP_POS(8, 0), MSG_MAP_COLUMNS); /* row 8 */
    gVsCurrentMsgId = 0x22; /* the screen's last line */
    Message_DrawCenteredLineVS(MSG_MAP_POS(14, 0), MSG_MAP_COLUMNS); /* row 14 */
}

/* DisplayCenteredMessageVS: sets the VS message id, resets the VS globals and calls
 * DrawCenteredLinesVS(0xcf, 0x68); the VS twin of DisplayCenteredMessage, and its sole
 * caller is DisplayOptionsMenuTextVS
 */
void Message::DisplayCenteredMessageVS(int msgID) {
    gVsCurrentMsgId = msgID;
    gVsMsgBoxOpen = 0;
    ResetGlobalsVS();
    gVsMsgDrawOnSubBg0 = 1;
    gVsMsgLineTiles = 0;
    DrawCenteredLinesVS(MSG_MAP_POS(6, 15), 104); /* map row 6, column 15; a 104-pixel field */
}

/* The VS twin of Message::DisplayOptionsMenuText: the same two option lines and
   centred footer, drawn from the VS text tables. */
void Message::DisplayOptionsMenuTextVS(s16 arg) {
    volatile int li;
    volatile unsigned short ls;
    int p, s;
    p = (u32)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET;
    li = 0;
    MI_CpuFill32((void *)p, li, MSG_GLYPH_CHAR_SIZE);
    s = (u32)G2S_GetBG0ScrPtr();
    ls = MSG_BLANK_TILE;
    MI_CpuFill16((void *)s, ls, MSG_SCREEN_SIZE);
    DisplayCenteredMessageVS(arg);
    gVsCurrentMsgId = VS_MSG_OPTIONS_MENU_LINES;
    gVsMsgDrawnLines = 1;
    DrawCenteredLinesVS(MSG_MAP_POS(12, 15), 40); /* map row 12, column 15; a 40-pixel field */
    gVsCurrentMsgId = gVsCurrentMsgId + 1;
    DrawCenteredLinesVS(MSG_MAP_POS(12, 23), 40); /* map row 12, column 23; a 40-pixel field */
    gVsMsgLineTiles = gVsMsgLineTiles << 1;
    gVsCurrentMsgId = VS_MSG_OPTIONS_MENU_FOOTER;
    Message_DrawCenteredLineVS(MSG_MAP_POS(20, 0), MSG_MAP_COLUMNS); /* row 20 */
}

/* DisplayControlSettingsTextVS: clears sub BG0 and lays out the VS message param0 line by
 * line; sole caller is dScEntry_c::EnterControlSettings (message 5)
 */
/* n holds the line's character count, a u8 like gVsMsgLineWidth it is read from. */
void Message::DisplayControlSettingsTextVS(int param0) {
    volatile int li;
    volatile unsigned short sv;
    u8 n;
    int m, i;
    short *scr;

    gVsCurrentMsgId = param0;
    gVsMsgBoxOpen = 0;
    ResetGlobalsVS();

    gVsMsgDrawOnSubBg0 = 1;
    gVsMsgLineTiles = 0;
    gVsMsgBg2NextTile = 0;

    {
        int *chr = (int *)((char *)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET);
        li = 0;
        MI_CpuFill32(chr, li, MSG_GLYPH_CHAR_SIZE);
    }

    {
        char *scr0 = (char *)G2S_GetBG0ScrPtr();
        sv = MSG_BLANK_TILE;
        MI_CpuFill16(scr0, sv, MSG_SCREEN_SIZE);
    }

    Message_DrawLineBG2VS();
    n = gVsMsgLineWidth;
    m = MSG_PX_TO_TILES(n);
    scr = (short *)G2_GetBG2ScrPtr() + MSG_MAP_COLUMNS + (MSG_MAP_COLUMNS / 2 - m / 2);
    i = 0;
    if (m > 0) {
        int v2 = m + MSG_GLYPH_SECOND_BLOCK_TILE;
        do {
            scr[i] = (i + MSG_GLYPH_SECOND_BLOCK_TILE);
            (scr + i)[MSG_MAP_COLUMNS] = v2;
            v2++;
            i++;
        } while (i < m);
    }
    DrawCenteredLinesVS(MSG_MAP_POS(5, 9), 112); /* map row 5, column 9; a 112-pixel field */

    gVsCurrentMsgId++;
    Message_DrawLineBG2VS();
    n = gVsMsgLineWidth;
    m = MSG_PX_TO_TILES(n);
    scr = (short *)G2_GetBG2ScrPtr() + 0x420 + (MSG_MAP_COLUMNS / 2 - m / 2); /* second line: row 1 of the next 0x400-entry screen block */
    i = 0;
    if (m > 0) {
        int mm = MSG_PX_TO_TILES(n);
        int d = gVsMsgBg2NextTile;
        int v1 = d - mm * 2 + MSG_GLYPH_SECOND_BLOCK_TILE;
        int v2 = d - mm + MSG_GLYPH_SECOND_BLOCK_TILE;
        do {
            scr[i] = v1;
            (scr + i)[MSG_MAP_COLUMNS] = v2;
            v1++;
            v2++;
            i++;
        } while (i < mm);
    }
    DrawCenteredLinesVS(MSG_MAP_POS(10, 9), 112); /* map row 10, column 9; a 112-pixel field */

    gVsCurrentMsgId++;
    Message_DrawLineBG2VS();
    n = gVsMsgLineWidth;
    m = MSG_PX_TO_TILES(n);
    scr = (short *)G2_GetBG2ScrPtr() + 0x820 + (MSG_MAP_COLUMNS / 2 - m / 2); /* third line: row 1 of the screen block after */
    i = 0;
    if (m > 0) {
        int mm = MSG_PX_TO_TILES(n);
        int d = gVsMsgBg2NextTile;
        int v1 = d - mm * 2 + MSG_GLYPH_SECOND_BLOCK_TILE;
        int v2 = d - mm + MSG_GLYPH_SECOND_BLOCK_TILE;
        do {
            scr[i] = v1;
            (scr + i)[MSG_MAP_COLUMNS] = v2;
            v1++;
            v2++;
            i++;
        } while (i < mm);
    }
    DrawCenteredLinesVS(MSG_MAP_POS(15, 9), 112); /* map row 15, column 9; a 112-pixel field */

    gVsMsgLineTiles = (gVsMsgLineTiles << 1);
    gVsCurrentMsgId++;
    Message_DrawCenteredLineVS(MSG_MAP_POS(20, 0), MSG_MAP_COLUMNS); /* row 20 */
}

void Message::DrawCenteredLinesVS(int p0, int p1) {
    int i;
    int idx = gVsCurrentMsgId;
    char *base = (char *)gVsMessageEntries;
    int n = (u8)(p1 >> 3); /* the field's width in tiles */

    gVsCurrentMsgEntry = (int)(base + idx * 8);
    gVsMsgTextCursor =
        (u8 *)(gVsMessageBankBase + (sizeof(MessageBankHeader) + sizeof(MessageDataSection)) +
               ((MessageInfoSection *)gVsMessageInfoSection)->sectionSize +
               ((MessageEntry *)(base + idx * 8))->textOffset);
    gVsMsgState = MSG_STATE_IDLE;

    do {
        MeasureLineVS(0);
        idx = gVsCurrentMsgId;
        if (idx == VS_MSG_EXTRA_TILES_A || idx == VS_MSG_EXTRA_TILES_B) {
            volatile int li;
            gVsMsgLineIndent = VS_MSG_INDENT_PX;
            n = (u8)((gVsMsgLineWidth + VS_MSG_INDENT_PX + MSG_TILE_PX_MASK) >> 3);
            {
                int cp = (u32)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET;
                li = 0;
                MI_CpuFill32((void *)(cp + (gVsMsgLineTiles << 6)), li, n << 6);
            }
            {
                short *scr = (short *)((u32)G2S_GetBG0ScrPtr() + p0 * 2);
                i = 0;
                if (n > 0) {
                    int v1 = (gVsMsgLineTiles << 1) + MSG_GLYPH_FIRST_TILE;
                    int v2 = n + v1;
                    do {
                        scr[i] = v1;
                        (scr + i)[MSG_MAP_COLUMNS] = v2;
                        v1++;
                        v2++;
                        i++;
                    } while (i < n);
                }
            }
            Message::LayoutLineVS();
            DrawLineVS(n);
            gVsMsgDrawnLines = 1;
            gVsMsgLineTiles = gVsMsgLineTiles + n;
            p0 = (unsigned short)(p0 + MSG_MAP_COLUMNS * 2);
        } else {
            volatile int li;
            gVsMsgLineIndent = ((p1 - gVsMsgLineWidth) >> 1);
            {
                int cp = (u32)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET;
                li = 0;
                MI_CpuFill32((void *)(cp + (gVsMsgLineTiles << 6)), li, n << 6);
            }
            {
                int v1, v2;
                short *scr = (short *)((u32)G2S_GetBG0ScrPtr() + p0 * 2);
                i = 0;
                if (n > 0) {
                    v1 = (gVsMsgLineTiles << 1) + MSG_GLYPH_FIRST_TILE;
                    v2 = n + v1;
                    do {
                        scr[i] = v1;
                        (scr + i)[MSG_MAP_COLUMNS] = v2;
                        v1++;
                        v2++;
                        i++;
                    } while (i < n);
                }
            }
            Message::LayoutLineVS();
            DrawLineVS(n);
            gVsMsgDrawnLines = 1;
            gVsMsgLineTiles = gVsMsgLineTiles + n;
            p0 = (unsigned short)(p0 + MSG_MAP_COLUMNS * 2);
        }
    } while (gVsMsgState != MSG_STATE_WAIT_CLOSE);
    gVsMsgState = MSG_STATE_IDLE;
}

void Message_DrawLineBG2VS(void) {
    volatile int li;
    int n;
    int idx = gVsCurrentMsgId;
    char *base = (char *)gVsMessageEntries;
    gVsCurrentMsgEntry = (int)(base + idx * 8);
    gVsMsgTextCursor =
        (u8 *)(gVsMessageBankBase + (sizeof(MessageBankHeader) + sizeof(MessageDataSection)) +
               ((MessageInfoSection *)gVsMessageInfoSection)->sectionSize +
               ((MessageEntry *)(base + idx * 8))->textOffset);
    Message::MeasureLineVS((void *)1);
    gVsMsgLineIndent = 0;
    n = (MSG_PX_TO_TILES(gVsMsgLineWidth)) << 6;
    {
        int p = (int)G2_GetBG2CharPtr() + ((gVsMsgBg2NextTile + MSG_GLYPH_SECOND_BLOCK_TILE) << 5);
        li = 0;
        MI_CpuFill32((void *)p, li, n);
    }
    Message::DrawGlyphRunVS(1);
    gVsMsgBg2NextTile = gVsMsgBg2NextTile + (u8)((MSG_PX_TO_TILES(gVsMsgLineWidth)) << 1);
}

extern "C" void Message_DrawCenteredLineVS(int mapPos, int width) {
    volatile int li;
    int n, i, oldc;
    short *scr;
    int idx = gVsCurrentMsgId;
    char *base = (char *)gVsMessageEntries;
    gVsCurrentMsgEntry = (int)(base + idx * 8);
    gVsMsgTextCursor =
        (u8 *)(gVsMessageBankBase + (sizeof(MessageBankHeader) + sizeof(MessageDataSection)) +
               ((MessageInfoSection *)gVsMessageInfoSection)->sectionSize +
               ((MessageEntry *)(base + idx * 8))->textOffset);
    Message::MeasureLineVS((void *)1);
    oldc = gVsMsgLineWidth;
    gVsMsgLineIndent = (((width << 3) - oldc) & 0xf) >> 1;
    gVsMsgLineWidth = oldc + gVsMsgLineIndent;
    n = (MSG_PX_TO_TILES(gVsMsgLineWidth)) << 6;
    {
        int p = (u32)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET + (gVsMsgLineTiles << 5);
        li = 0;
        MI_CpuFill32((void *)p, li, n);
    }
    {
        int mapAddr = (u32)G2S_GetBG0ScrPtr() + mapPos * 2;
        scr = (short *)(mapAddr + ((unsigned short)((width - (MSG_PX_TO_TILES(oldc))) >> 1)) * 2);
    }
    for (i = 0; i < MSG_PX_TO_TILES(gVsMsgLineWidth); i++) {
        scr[i] = gVsMsgLineTiles + MSG_GLYPH_FIRST_TILE + i;
        (&scr[i])[MSG_MAP_COLUMNS] = gVsMsgLineTiles + MSG_GLYPH_FIRST_TILE + MSG_PX_TO_TILES(gVsMsgLineWidth) + i;
    }
    Message::DrawGlyphRunVS(0);
    gVsMsgLineTiles = gVsMsgLineTiles + (u8)((MSG_PX_TO_TILES(gVsMsgLineWidth)) << 1);
}

void Message::DisplayPauseTextVS(unsigned short n) {
    volatile int li;
    volatile unsigned short ls;
    int p, s;
    gVsCurrentMsgId = n;
    gVsMsgLineTiles = 0;
    gVsMsgDrawOnSubBg0 = 1;
    p = (u32)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET;
    li = 0;
    MI_CpuFill32((void *)p, li, MSG_GLYPH_CHAR_SIZE);
    s = (u32)G2S_GetBG0ScrPtr();
    ls = MSG_BLANK_TILE;
    MI_CpuFill16((void *)s, ls, MSG_SCREEN_SIZE);
    Message_DrawCenteredLineVS(MSG_MAP_POS(6, 0), MSG_MAP_COLUMNS); /* row 6 */
    gVsCurrentMsgId = gVsCurrentMsgId + 1;
    Message_DrawCenteredLineVS(MSG_MAP_POS(11, 0), MSG_MAP_COLUMNS); /* row 11 */
    gVsCurrentMsgId = 0x22; /* the screen's last line */
    Message_DrawCenteredLineVS(MSG_MAP_POS(16, 0), MSG_MAP_COLUMNS); /* row 16 */
}

/* The VS twin of Message::DisplayDontSaveText: message `n` in the box, then the
   two centred answer lines. */
void Message::DisplayDontSaveTextVS(unsigned short n) {
    volatile int li;
    volatile unsigned short ls;
    int p, s;
    gVsMsgBoxOpen = 0;
    ResetGlobalsVS();
    gVsMsgDrawOnSubBg0 = 1;
    gVsMsgLineTiles = 0;
    p = (u32)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET;
    li = 0;
    MI_CpuFill32((void *)p, li, MSG_GLYPH_CHAR_SIZE);
    s = (u32)G2S_GetBG0ScrPtr();
    ls = MSG_BLANK_TILE;
    MI_CpuFill16((void *)s, ls, MSG_SCREEN_SIZE);
    gVsCurrentMsgId = n;
    DrawCenteredLinesVS(MSG_MAP_POS(8, 5), 176); /* map row 8, column 5; a 176-pixel field */
    gVsCurrentMsgId = VS_MSG_YES;
    gVsMsgLineTiles = gVsMsgLineTiles << 1;
    Message_DrawCenteredLineVS(MSG_MAP_POS(20, 5), 10); /* "yes": row 20, column 5, 10 tiles wide */
    gVsCurrentMsgId = gVsCurrentMsgId + 1;
    Message_DrawCenteredLineVS(MSG_MAP_POS(20, 17), 10); /* "no": row 20, column 17, 10 tiles wide */
}

void Message::ResetGlobalsVS(void) {
    gVsMsgDrawnLines = 0;
    gVsMsgLineIndex = 0;
    gVsMsgPageScrolls = 0 * 0;
    gVsMsgState = MSG_STATE_LAYOUT;
    gVsMsgChoiceMode = 0;
    gVsMsgChoiceIndex = 0;
    gVsMsgChoiceResult = 0;
    gVsMsgAppendToLine = 0;
    gVsMsgBoxStyle = 0;
    gVsMsgDrawOnSubBg0 = 0;
    gVsMsgLineTiles = 0;
    gVsMsgLineIndent = 0;
}

void Message::OpenMessageVS(int msgID) {
    u16 *scr;
    s32 i;
    s32 cols;
    s32 last;
    u8 t;
    volatile s32 li;
    volatile u16 ls;

    if (((MessageInfoSection *)gVsMessageInfoSection)->messageCount <= (u16)msgID) {
        return;
    }

    gVsCurrentMsgId = msgID;
    ResetGlobalsVS();

    gVsMsgBoxOpen = 1;
    gVsMsgBoxWinLeft = MSG_BOX_OPEN_FROM_X;
    gVsMsgBoxWinTop = MSG_BOX_OPEN_FROM_Y;
    gVsMsgBoxStyle = 0;
    gVsCurrentMsgEntry = (int)((char *)gVsMessageEntries + gVsCurrentMsgId * 8);
    gVsMsgTextCursor =
        (u8 *)(gVsMessageBankBase + (sizeof(MessageBankHeader) + sizeof(MessageDataSection)) +
               ((MessageInfoSection *)gVsMessageInfoSection)->sectionSize +
               ((MessageEntry *)((char *)gVsMessageEntries + gVsCurrentMsgId * 8))->textOffset);
    gVsMsgLineTiles = ((((MessageEntry *)gVsCurrentMsgEntry)->width + MSG_TILE_PX_MASK) / MSG_TILE_PX);
    gVsMsgBoxCenterX = MSG_SCREEN_CENTER_X;
    gVsMsgBoxLeft = (((MSG_MAP_COLUMNS - (gVsMsgLineTiles + MSG_BOX_BORDER_TILES)) / 2) * 8);
    gVsMsgBoxCenterY = 0x63; /* centre y of the box, px */
    gVsMsgBoxTop = (0x64 - /* top edge, px */ (((((MessageEntry *)gVsCurrentMsgEntry)->lineCount * 2 + 1) * 8) / 2));
    gVsMsgBoxWinLeft = MSG_SCREEN_CENTER_X;
    gVsMsgBoxWinTop = 0x63; /* the window opens from the box's centre */
    gVsMsgOpenAnimStep = 0;
    gVsMsgLineIndent = 0;
    gNextActorUpdateMask |= 0x800000; /* ACTOR_UPDATE_MASK_TALK */

    {
        void *p = (char *)G2_GetBG3CharPtr() + MSG_GLYPH_CHAR_OFFSET;
        li = 0;
        MI_CpuFill32(p, li, MSG_GLYPH_CHAR_SIZE_EXTENDED);
    }

    {
        void *s = G2_GetBG3ScrPtr();
        ls = 0x37f; /* the blank tile of this screen's palette-0 map */
        MI_CpuFill16(s, ls, MSG_SCREEN_SIZE);
    }

    scr = (u16 *)G2_GetBG3ScrPtr() + MSG_MAP_POS(1, 1); /* inside the box's border */
    SetBg3Offset(-gVsMsgBoxLeft, 4 - gVsMsgBoxTop); /* BG3 scroll, px: the box left, and the box top less 4 */

    i = 0;
    cols = gVsMsgLineTiles;
    if ((cols * (((MessageEntry *)gVsCurrentMsgEntry)->lineCount) * 2) > 0) {
        last = cols - 1;
        do {
            s32 rem = i % cols;
            scr[rem] = (i + MSG_GLYPH_FIRST_TILE);
            if (last == rem) {
                scr += MSG_MAP_COLUMNS;
            }
            i++;
        } while (i < (cols * (((MessageEntry *)gVsCurrentMsgEntry)->lineCount) * 2));
    }

    t = gVsMsgState;
    if (t < MSG_STATE_FIRST_WAITING) {
        do {
            UpdateVS();
            t = gVsMsgState;
        } while (t < MSG_STATE_FIRST_WAITING);
    }
    gVsMsgStateAfterOpen = t;

    G2_SetBlendBrightness((gMainScreenLayers ^ DISPLAY_LAYER_OBJ) | GX_BLEND_PLANEMASK_BD, -8); /* darken by 8/16 */

    G2_SetWnd0InsidePlane(gMainScreenLayers | GX_WND_PLANEMASK_BG3, 1);
    G2_SetWndOutsidePlane(GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 |
                              GX_WND_PLANEMASK_OBJ,
                          0);
    G2_SetWnd0Position(gVsMsgBoxWinLeft, gVsMsgBoxWinTop, gVsMsgBoxCenterX * 2 - gVsMsgBoxWinLeft + 1,
                       gVsMsgBoxCenterY * 2 - gVsMsgBoxWinTop + 1);

    gVsMsgState = MSG_STATE_IDLE;
    GX_SetVisibleWnd(GX_WNDMASK_W0);
    gMainScreenLayers |= DISPLAY_LAYER_BG3;
    GX_SetVisiblePlane(gMainScreenLayers);
}

/* The two EUR font character files in c2d.narc. */
enum LoadFont3D_ArchivedFile {
    ASSET_D_2D_MARIO_3DFONT_16_16_PAL_NCG_BIN = 0x980d,
    ASSET_D_2D_MARIO_3DFONT_PAL_NCG_BIN = 0x980e,
};

void LoadFont3D(void) {
    void *r5;
    void *r4;

    r5 = LoadFile(ASSET_D_2D_MARIO_3DFONT_PAL_NCG_BIN);
    MI_CpuCopy32(r5, G2_GetBG3CharPtr(), 0x4000); /* the font's character file, 0x4000 bytes */

    r4 = LoadFile(ASSET_D_2D_MARIO_3DFONT_16_16_PAL_NCG_BIN);
    DecompressLZ16(r4, (u8 *)G2_GetBG3CharPtr() + MSG_LARGE_FONT_CHAR_OFFSET);

    Deallocate(r4);
    Deallocate(r5);

    Message::LoadTextVS();

    gVsMsgBoxOpen = 0;
    gVsCurrentMsgId = -1;
}

/* Points the VS-mode text blob at the table for the console's language, then hands
 * to SetTextGlobalsVS to split it into the four pointers the renderer reads.
 * The order is a descending chain rather than a switch, and the final `else` is the
 * default rather than a sixth language -- languages 5..2 have their own tables and
 * everything else falls back to the last table. */
void Message::LoadTextVS() {
    if (GetOwnerLanguage() == OWNER_LANGUAGE_SPANISH) {
        gVsMessageBankBase = (int)&sVsMessagesSpanish;
    } else if (GetOwnerLanguage() == OWNER_LANGUAGE_ITALIAN) {
        gVsMessageBankBase = (int)&sVsMessagesItalian;
    } else if (GetOwnerLanguage() == OWNER_LANGUAGE_GERMAN) {
        gVsMessageBankBase = (int)&sVsMessagesGerman;
    } else if (GetOwnerLanguage() == OWNER_LANGUAGE_FRENCH) {
        gVsMessageBankBase = (int)&sVsMessagesFrench;
    } else {
        gVsMessageBankBase = (int)&sVsMessagesEnglish;
    }
    Message::SetTextGlobalsVS();
}
