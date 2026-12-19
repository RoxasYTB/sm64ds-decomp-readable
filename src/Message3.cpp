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
 *   Kept (#821 r82): gVsMsgGlyphBuffer[i + j * 16], *(gVsMsgGlyphBuffer + ...) and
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
    case 2:
        return 1;
    case 3:
        return 2;
    case 4:
        return 3;
    case 5:
        return 4;
    default:
        return 0;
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
               j < 256) {
            j++;
        }

        if (j == 256) {
            *out = 0x47;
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
        u8 b[8];
    };
    struct S *p = (struct S *)gVsMsgTextCursor;
    u16 v = p->b[4] | (p->b[3] << 8);
    u8 idx;
    switch (v) {
    case 0:
        gVsMsgChoiceLine = gVsMsgLineIndex;
        break;
    case 1:
        idx = gVsMsgChoiceIndex;
        gVsMsgChoiceIndex = idx + 1;
        gVsMsgChoicePositions[idx] = gVsMsgCharCount;
        AddCharVS(0x4d);
        gVsMsgChoiceMode = MSG_CHOICE_MODE_ROW;
        break;
    case 2:
        idx = gVsMsgChoiceIndex;
        gVsMsgChoiceIndex = idx + 1;
        gVsMsgChoicePositions[idx] = gVsMsgLineIndex;
        AddCharVS(0x4d);
        gVsMsgChoiceMode = MSG_CHOICE_MODE_3;
        break;
    case 3:
        idx = gVsMsgChoiceIndex;
        gVsMsgChoiceIndex = idx + 1;
        gVsMsgChoicePositions[idx] = gVsMsgLineIndex;
        AddCharVS(0x4d);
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
    mode = (u16)(g[4] | (g[3] << 8));
    switch (mode) {
    case 0:
        sub = g[5];
        num = 0;
        seen = num;
        cnt = g[6];
        switch (sub) {
        case 0:
            num = (cnt - NumStars()) & 0xff;
            break;
        case 1:
            num = NumRabbitsCaught() & 0xff;
            break;
        }
        for (i = 0; i < 3; i++) {
            q = num / sVsDecimalPlaceValues[i];
            if (q != 0 || seen != 0 || i == 2) {
                Message::AddCharVS(sVsDigitGlyphs[q]);
                seen = 1;
            }
            num = (num % sVsDecimalPlaceValues[i]) & 0xff;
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
    AddCharVS((sVsStarGlyphPairs[idx] + 1) & 0xff);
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

    base = (u32 *)((int)G2_GetBG3CharPtr() + 0x4000);

    for (i = 0; i < (cnt = ((MessageEntry *)gVsCurrentMsgEntry)->lineCount * 2); i++) {
        for (j = 0; j < gVsMsgLineTiles; j++) {
            /* scroll the tile up four pixel rows (4 bytes per 4bpp row) */
            MI_CpuCopy32(base + 4, base, 0x10);
            if (i == ((MessageEntry *)gVsCurrentMsgEntry)->lineCount * 2 - 1) {
                base[4] = 0;
                base[5] = 0;
                base[6] = 0;
                base[7] = 0;
            } else {
                MI_CpuCopy32(base + gVsMsgLineTiles * 8, base + 4, 0x10);
            }
            base += 8;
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

        dst = (u32 *)((int)G2_GetBG3CharPtr() + ((gVsMsgLineTiles * (cnt - 1) + 0x200) << 5) + 0x10);
        col = gVsMsgLineIndent;
        count = gVsMsgCharCount;

        j = 0;
        if (count > 0) {
            rowIdx = gVsMsgScrollStep;
            inc = gVsMsgCharWidths;
            do {
                u32 *q;
                rem = col & 7;
                blk = col >> 3;
                wordIdx = blk << 3;
                q = &dst[wordIdx];
                q[0] |= sVsGlyphRowHighMasks[rem] & gVsMsgGlyphBuffer[rowIdx + 0];
                q[1] |= sVsGlyphRowHighMasks[rem] & gVsMsgGlyphBuffer[rowIdx + 1];
                i2 = rowIdx + 2;
                q[2] |= sVsGlyphRowHighMasks[rem] & gVsMsgGlyphBuffer[i2];
                i3 = rowIdx + 3;
                q[3] |= sVsGlyphRowHighMasks[rem] & gVsMsgGlyphBuffer[i3];
                if (rem != 0) {
                    /* the next tile's first four rows (8 words on) */
                    q[8] = sVsGlyphRowLowMasks[rem] & gVsMsgGlyphBuffer[rowIdx + 0];
                    q[9] = sVsGlyphRowLowMasks[rem] & gVsMsgGlyphBuffer[rowIdx + 1];
                    q[10] = sVsGlyphRowLowMasks[rem] & gVsMsgGlyphBuffer[i2];
                    q[11] = sVsGlyphRowLowMasks[rem] & gVsMsgGlyphBuffer[i3];
                }
                col = (col + *inc) & 0xff;
                rowIdx += 16;
                inc++;
                j++;
            } while (j < count);
        }
    }

    gVsMsgScrollStep += 3;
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
        chr = (u32 *)((char *)G2_GetBG2CharPtr() + ((gVsMsgBg2NextTile + 0x280 + (x >> 3)) << 5));
    else if (screen == 0)
        chr = (u32 *)((char *)G2S_GetBG0CharPtr() + ((gVsMsgLineTiles + 0x200 + (x >> 3)) << 5));
    else
        chr = (u32 *)((char *)G2_GetBG3CharPtr() + ((gVsMsgLineTiles + 0x200 + (x >> 3)) << 5));

    if ((x & 0xf) == 0) {
        MI_CpuCopy32((char *)buf + ((((c & 0xf) << 1) + ((c & 0xf0) << 2)) << 5), chr, 0x40);
        pitch = (gVsMsgLineWidth + 7) / 8;
        MI_CpuCopy32((char *)buf + (((c & 0xf) + (((c & 0xf0) << 1) + 0x10)) << 6),
                     (chr + pitch * 8), 0x40);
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
        lo = c & 0xf;
        hi = c & 0xf0;
        src = (u32 *)((char *)buf + (((lo << 1) + (hi << 2)) << 5));
        src2 = src + 8;
        n = (int)sLargeFontGlyphWidths[c];
        i = 0;
        stride = ((gVsMsgLineWidth + 7) / 8) << 3;
        m = x & 7;
        sh = m << 2;
        k = 8 - m;
        rsh = k << 2;
        for (; i < 16; i++) {
            idx = (i >> 3) * stride + (i & 7);
            chr[idx] |= *src << sh;
            rem = n;
            rem -= k;
            if (rem > 0) {
                (chr + idx)[8] = (*src >> rsh) | (*src2 << sh);
                rem = rem - 8;
            }
            if (rem > 0)
                *(u32 *)((char *)chr + (idx << 2) + 0x40) = *src2 >> rsh;
            src += 1;
            src2 += 1;
            if (i == 7) {
                src += 0xf8;
                src2 += 0xf8;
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
    base = (int)G2_GetBG3CharPtr() + 0x8000;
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
            val = (u16)(cmd[4] | (cmd[3] << 8));
            if (param == 1 && val == 1) {
                LoadPlayerNameVS(m);
                i = z;
                if (i < gVsPlayerNameLength) {
                    u8 *p = gVsPlayerNameGlyphs;
                    do {
                        BlitGlyphVS(sl, *p, acc, (void *)base);
                        acc = (acc + sLargeFontGlyphWidths[*p]) & 0xff;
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
            acc = (acc + sLargeFontGlyphWidths[op]) & 0xff;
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
                      (((gVsMsgDrawnLines * gVsMsgLineTiles << 1) + 0x200) << 5));
    else
        dst = (u32 *)((char *)G2_GetBG3CharPtr() +
                      (((gVsMsgDrawnLines * gVsMsgLineTiles << 1) + 0x200) << 5));

    skip = (n - 1) << 5;
    col0 = gVsMsgLineIndent;
    count = gVsMsgCharCount;
    col = col0;

    for (i = 0; i < 16; i++) {
        for (j = 0; j < count; j++) {
            blk = col >> 3;
            wordIdx = blk << 3;
            rem = col & 7;
            dst[wordIdx] = (sVsGlyphRowHighMasks[rem] & gVsMsgGlyphBuffer[i + j * 16]) | dst[wordIdx];
            if (rem != 0)
                (&dst[wordIdx])[8] =
                    sVsGlyphRowLowMasks[rem] & *(u32 *)((char *)gVsMsgGlyphBuffer + ((i + j * 16) << 2));
            col = (col + gVsMsgCharWidths[j]) & 0xff;
        }
        dst++;
        if (i == 7)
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
    if (sh == 2) {
        ip = (int *)(((char *)gVsMsgFontWorkBuffer) + (((c & 0x1f) + ((c & 0xe0) << 1)) << 5));
    } else if (sh == 1) {
        ip = (int *)(((char *)G2S_GetBG1CharPtr()) + (((c & 0x1f) + ((c & 0xe0) << 1)) << 5));
    } else {
        ip = (int *)(((char *)G2_GetBG3CharPtr()) + (((c & 0x1f) + ((c & 0xe0) << 1)) << 5));
    }
    mask = sVsTextColorMasks[gVsMsgBoxStyle];
    sh = gVsMsgPenXInTile;
    for (i = 0; i < 16; i++) {
        word = *(ip++);
        masked = word;
        masked = masked & mask;
        if (sh != 0) {
            masked = (masked >> ((8 - sh) << 2)) | (masked << (sh << 2));
            gVsMsgGlyphBuffer[gVsMsgGlyphCount] = masked;
        } else {
            gVsMsgGlyphBuffer[gVsMsgGlyphCount] = masked;
        }
        if (i == 7) {
            ip += 0xf8;
        }
        gVsMsgGlyphCount = gVsMsgGlyphCount + 1;
    }

    {
        unsigned char width = sSmallFontGlyphWidths[c];
        gVsMsgPenXInTile = (sh + width) & 7;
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
            v = entry[4] | (entry[3] << 8);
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

    gVsMsgPenXInTile = gVsMsgLineIndent & 7;
    flag = 0;
    if (gVsMsgAppendToLine == 0) {
        volatile int zero = 0;
        gVsMsgGlyphCount = 0;
        gVsMsgCharCount = 0;
        gVsMsgLineWidth = 0;
        MI_CpuFill32(gVsMsgGlyphBuffer, zero, 0xf00);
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
                    if (cc < s[6]) {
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
                if (cc != s[6]) {
                    gVsMsgLineIndex = cc + 1;
                    gVsMsgState = MSG_STATE_SCROLL;
                    gVsMsgScrollStep = 0;
                    if (gVsMsgLineIndex != s[6])
                        gVsMsgTextCursor = p + 1;
                } else {
                    gVsMsgState = MSG_STATE_WAIT_PAGE;
                }
                return;
            } else {
                u8 *s = (u8 *)gVsCurrentMsgEntry;
                u8 cc = gVsMsgLineIndex;
                if (cc != s[6]) {
                    gVsMsgLineIndex = cc + 1;
                    if (gVsMsgLineIndex != s[6])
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
                mask = 1;
            }
            if (gVsMsgBoxWinTop <= gVsMsgBoxTop) {
                mask |= 2;
                gVsMsgBoxWinTop = gVsMsgBoxTop;
            }
            if (mask == 3)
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
        gVsMsgBoxWinLeft += 7;
        gVsMsgBoxWinTop += 5;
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
        gSubScreenLayers &= ~2;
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
        if (gVsMsgScrollStep != 16) {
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
        if (t > 0x80) {
            gVsMsgChoiceIndex = 1;
        } else if (t < -0x80) {
            gVsMsgChoiceIndex = 0;
        } else if (gSaveBlock.file.controllerMode == 0 &&
                   (gPadDataPressed[gActivePlayerSlot * 2] & 0x30)) {
            gVsMsgChoiceIndex ^= 1;
        }
        {
            int r5 = gVsMsgChoicePositions[gVsMsgChoiceIndex] * 9 + gVsMsgBoxLeft + 12;
            int r4 = gVsMsgBoxTop + (gVsMsgChoiceLine * 16) + 14;
            if (gGlobalTimer & (0x10 / gFrameStep)) {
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
        if (t > 0x80) {
            gVsMsgChoiceIndex = 1;
        } else if (t < -0x80) {
            gVsMsgChoiceIndex = 0;
        } else if (gSaveBlock.file.controllerMode == 0 &&
                   (gPadDataPressed[gActivePlayerSlot * 2] & 0xC0)) {
            gVsMsgChoiceIndex ^= 1;
        }
        {
            int r5 = gVsMsgBoxLeft + 12;
            int r4 = gVsMsgBoxTop + (gVsMsgChoicePositions[gVsMsgChoiceIndex] * 16) + 14;
            if (gGlobalTimer & (0x10 / gFrameStep)) {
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
            if (gVsMsgChoiceTouchDragY > 16) {
                gVsMsgChoiceTouchDragY = 16;
                gVsMsgChoiceTouchAnchorY = debval - 16;
            } else if (gVsMsgChoiceTouchDragY < 0) {
                gVsMsgChoiceTouchDragY = 0;
                gVsMsgChoiceTouchAnchorY = debval;
            }
            switch (gVsMsgChoiceIndex) {
            case 0:
                if (gVsMsgChoiceTouchDragY > 0 && gVsMsgChoiceTouchDragY >= 8) {
                    gVsMsgChoiceIndex += 1;
                }
                break;
            case 1:
                if (gVsMsgChoiceTouchDragY > 0) {
                    if (gVsMsgChoiceTouchDragY >= 16) {
                        gVsMsgChoiceIndex += 1;
                    } else if (gVsMsgChoiceTouchDragY <= 6) {
                        gVsMsgChoiceIndex -= 1;
                    }
                }
                break;
            case 2:
                if (gVsMsgChoiceTouchDragY > 0 && gVsMsgChoiceTouchDragY <= 14) {
                    gVsMsgChoiceIndex -= 1;
                }
                break;
            }
        } else if (gSaveBlock.file.controllerMode == 0) {
            u16 mask = gPadDataPressed[idx * 2];
            if (mask & 0xC0) {
                u8 target = (mask & 0x40) ? 0 : 2;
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
            int r5 = gVsMsgBoxLeft + 12;
            int r4 = gVsMsgBoxTop + (gVsMsgChoicePositions[gVsMsgChoiceIndex] * 16) + 14;
            if (gGlobalTimer & (0x10 / gFrameStep)) {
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
            int r5 = ((gVsMsgBoxCenterX * 2) - 6) - gVsMsgBoxLeft;
            int r4 = ((gVsMsgBoxCenterY * 2) + 2) - gVsMsgBoxTop;
            if (!(gGlobalTimer & (0x10 / gFrameStep))) {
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
    int infoSection = bankBase + 0x20;
    gVsMessageBankHeader = bankBase;
    gVsMessageInfoSection = (int *)infoSection;
    int dataSection = infoSection + ((MessageInfoSection *)infoSection)->sectionSize;
    gVsMessageDataSection = dataSection;
    gVsMessageEntries = bankBase + 0x30;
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

    gVsCurrentMsgId = 0x20;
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

    p = (int)G2_GetBG3CharPtr() + 0x4000;
    li = 0;
    MI_CpuFill32((void *)p, li, 0x2000);

    s = (int)G2_GetBG3ScrPtr();
    ls = MSG_BLANK_TILE;
    MI_CpuFill16((void *)s, ls, 0x800);

    if (a < 0) {
        return;
    }

    gVsNamePlayerSlot = a;
    MeasureLineVS(0);

    w = 256 - gVsMsgLineWidth;
    gVsMsgLineIndent = ((w >> 1) & 7);
    q = (u16 *)G2_GetBG3ScrPtr() + 0x20 + (u16)(w / 8 >> 1);
    c = gVsMsgLineIndent;
    n = (gVsMsgLineWidth + c + 7) >> 3;
    i = 0;
    if (n > 0) {
        v2 = n + 0x200;
        do {
            q[i] = (i + 0x200);
            (q + i)[0x20] = v2;
            v2++;
            i++;
        } while (i < n);
    }

    gVsMsgAppendToLine = 1;
    gVsMsgBoxStyle = 4;
    gVsMsgPenXInTile = c;
    gVsMsgCharCount = 0;
    gVsMsgLineWidth = 0;
    old94 = gVsMsgDrawOnSubBg0;
    gVsMsgDrawOnSubBg0 = 0;
    Message::LayoutLineVS();

    gVsMsgLineWidth = gVsMsgLineWidth + gVsMsgLineIndent;
    DrawLineVS((u8)((gVsMsgLineWidth + 7) >> 3));

    gVsMsgDrawOnSubBg0 = old94;
    gVsMsgBoxStyle = 0;
    gVsMsgBg2NextTile = (((gVsMsgLineWidth + 7) >> 3) << 1);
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

    base = (int)G2_GetBG3CharPtr() + 0x8000;
    gVsMsgLineTiles = 0;
    gVsMsgLineWidth = 0;
    gVsNamePlayerSlot = a2;

    {
        int cp = (u32)G2S_GetBG0CharPtr() + 0x4000;
        li = 0;
        MI_CpuFill32((void *)(cp + (gVsMsgLineTiles << 5)), li, 0x800);
    }
    scr = (short *)((u32)G2S_GetBG0ScrPtr() + a0 * 2);
    LoadPlayerNameVS(1);

    old = gVsMsgLineWidth;
    gVsMsgLineIndent = (((a1 << 3) - old) >> 1) & 7;
    acc = gVsMsgLineIndent;
    cnt = (unsigned char)((a1 - (old + 7) / 8) >> 1);
    gVsMsgLineWidth = old + acc;
    i = 0;
    if (i < gVsPlayerNameLength) {
        p = gVsPlayerNameGlyphs;
        do {
            BlitGlyphVS(0, *p, acc, (void *)base);
            acc = (acc + sLargeFontGlyphWidths[*p]) & 0xff;
            p++;
            i++;
        } while (i < gVsPlayerNameLength);
    }

    scr += cnt;
    {
        int j = 0;
        int v2;
        int n = (gVsMsgLineWidth + 7) / 8;
        if (n > 0) {
            v2 = n + 0x200;
            do {
                scr[j] = j + 0x200;
                (scr + j)[0x20] = v2;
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
        int *dst = (int *)((int)G2_GetBG3CharPtr() + 0x4000);
        v = 0;
        MI_CpuFill32(dst, v, 0x2000);
        MI_CpuFill16(G2_GetBG3ScrPtr(), fill = 0x2ff, 0x800);
    } else {
        volatile u16 fill;
        volatile s32 v;
        int *dst = (int *)((int)G2S_GetBG0CharPtr() + 0x4000);
        v = 0;
        MI_CpuFill32(dst, v, 0x2000);
        MI_CpuFill16(G2S_GetBG0ScrPtr(), fill = 0x2ff, 0x800);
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

    MI_CpuFill32(gVsMsgGlyphBuffer, li4, 0xf00);

    if (arg2 == 0) {
        x = (arg0 * 2 + 8) << 0x15;
        gVsMsgDrawOnSubBg0 = 1;
        t = x >> 16;
        d = (char *)((u32)G2S_GetBG0ScrPtr() + (((x >> 16) & 0xffe0) << 1));
        sv0 = MSG_BLANK_TILE;
        MI_CpuFill16(d, sv0, 0x80);
        if (arg1 < 0)
            return;
        LoadPlayerNameVS(0);
        gVsMsgLineIndent = ((256 - gVsMsgLineWidth) >> 1);
        n = gVsPlayerNameLength;
        gVsMsgPenXInTile = gVsMsgLineIndent & 7;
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
        gVsMsgLineTiles = (arg0 * 0x18 + gVsMsgBg2NextTile);
        {
            int cp = (u32)G2S_GetBG0CharPtr() + 0x4000;
            int *dst = (int *)(cp + (gVsMsgLineTiles << 5));
            li8 = 0;
            MI_CpuFill32(dst, li8, 0x300);
        }
        base = (u16 *)((u32)G2S_GetBG0ScrPtr() + ((t + (gVsMsgLineIndent >> 3)) << 1));
        {
            u32 ch = gVsMsgLineTiles;
            x = ch + 0x200;
            v1 = ch + 0x20c;
        }
        i = 0;
        do {
            base[i] = x;
            (base + i)[0x20] = v1;
            i++;
            x++;
            v1++;
        } while (i < 12);
        gVsMsgLineIndent &= 7;
        gVsMsgLineTiles = (gVsMsgLineTiles >> 1);
        gVsMsgDrawnLines = 1;
        DrawLineVS(12);
    } else {
        gVsMsgDrawOnSubBg0 = 0;
        d = (char *)G2_GetBG3ScrPtr() + (arg0 << 1);
        sv2 = MSG_BLANK_TILE;
        MI_CpuFill16(d, sv2, 0x80);
        LoadPlayerNameVS(0);
        n = gVsPlayerNameLength;
        gVsMsgLineIndent = 4;
        gVsMsgPenXInTile = 4;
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
        gVsMsgLineTiles = (arg1 * 0x18 + gVsMsgBg2NextTile);
        {
            int cp = (int)G2_GetBG3CharPtr() + 0x4000;
            int *dst = (int *)(cp + (gVsMsgLineTiles << 5));
            liC = 0;
            MI_CpuFill32(dst, liC, 0x300);
        }
        base = (u16 *)((char *)G2_GetBG3ScrPtr() + ((arg0 + (gVsMsgLineIndent >> 3)) << 1));
        {
            u32 ch = gVsMsgLineTiles;
            x = ch + 0x200;
            v1 = ch + 0x20c;
        }
        i = 0;
        do {
            base[i] = x;
            (base + i)[0x20] = v1;
            i++;
            x++;
            v1++;
        } while (i < 12);
        gVsMsgLineIndent &= 7;
        gVsMsgLineTiles = (gVsMsgLineTiles >> 1);
        gVsMsgDrawnLines = 1;
        DrawLineVS(12);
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
        int *dst = (int *)((u32)G2S_GetBG0CharPtr() + 0x4000);
        z = 0;
        MI_CpuFill32(dst, z, 0x2000);
    }
    {
        char *dst = (char *)G2S_GetBG0ScrPtr();
        v = MSG_BLANK_TILE;
        MI_CpuFill16(dst, v, 0x800);
    }
    gVsCurrentMsgId = 0x18;
    Message_DrawCenteredLineVS(0x280, 0x20);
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
    case 0x13:
    case 0x15:
        p = (u32)G2S_GetBG0CharPtr() + 0x4000;
        li0 = 0;
        MI_CpuFill32((void *)p, li0, 0x3000);
        s = (u32)G2S_GetBG0ScrPtr();
        ls0 = 0x37f;
        MI_CpuFill16((void *)s, ls0, 0x800);
        break;
    default:
        p = (u32)G2S_GetBG0CharPtr() + 0x4000;
        li1 = 0;
        MI_CpuFill32((void *)p, li1, 0x2000);
        s = (u32)G2S_GetBG0ScrPtr();
        ls1 = MSG_BLANK_TILE;
        MI_CpuFill16((void *)s, ls1, 0x800);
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
    p = (u32)G2S_GetBG0CharPtr() + 0x4000;
    li = 0;
    MI_CpuFill32((void *)p, li, 0x2000);
    s = (u32)G2S_GetBG0ScrPtr();
    ls = MSG_BLANK_TILE;
    MI_CpuFill16((void *)s, ls, 0x800);
    Message_DrawCenteredLineVS(0x100, 0x20);
    gVsCurrentMsgId = 0x22;
    Message_DrawCenteredLineVS(0x1c0, 0x20);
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
    DrawCenteredLinesVS(0xcf, 0x68);
}

/* The VS twin of Message::DisplayOptionsMenuText: the same two option lines and
   centred footer, drawn from the VS text tables. */
void Message::DisplayOptionsMenuTextVS(s16 arg) {
    volatile int li;
    volatile unsigned short ls;
    int p, s;
    p = (u32)G2S_GetBG0CharPtr() + 0x4000;
    li = 0;
    MI_CpuFill32((void *)p, li, 0x2000);
    s = (u32)G2S_GetBG0ScrPtr();
    ls = MSG_BLANK_TILE;
    MI_CpuFill16((void *)s, ls, 0x800);
    DisplayCenteredMessageVS(arg);
    gVsCurrentMsgId = 0xc;
    gVsMsgDrawnLines = 1;
    DrawCenteredLinesVS(0x18f, 0x28);
    gVsCurrentMsgId = gVsCurrentMsgId + 1;
    DrawCenteredLinesVS(0x197, 0x28);
    gVsMsgLineTiles = gVsMsgLineTiles << 1;
    gVsCurrentMsgId = 8;
    Message_DrawCenteredLineVS(0x280, 0x20);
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
        int *chr = (int *)((char *)G2S_GetBG0CharPtr() + 0x4000);
        li = 0;
        MI_CpuFill32(chr, li, 0x2000);
    }

    {
        char *scr0 = (char *)G2S_GetBG0ScrPtr();
        sv = MSG_BLANK_TILE;
        MI_CpuFill16(scr0, sv, 0x800);
    }

    Message_DrawLineBG2VS();
    n = gVsMsgLineWidth;
    m = (n + 7) / 8;
    scr = (short *)G2_GetBG2ScrPtr() + 0x20 + (16 - m / 2);
    i = 0;
    if (m > 0) {
        int v2 = m + 0x280;
        do {
            scr[i] = (i + 0x280);
            (scr + i)[0x20] = v2;
            v2++;
            i++;
        } while (i < m);
    }
    DrawCenteredLinesVS(0xa9, 0x70);

    gVsCurrentMsgId++;
    Message_DrawLineBG2VS();
    n = gVsMsgLineWidth;
    m = (n + 7) / 8;
    scr = (short *)G2_GetBG2ScrPtr() + 0x420 + (16 - m / 2);
    i = 0;
    if (m > 0) {
        int mm = (n + 7) / 8;
        int d = gVsMsgBg2NextTile;
        int v1 = d - mm * 2 + 0x280;
        int v2 = d - mm + 0x280;
        do {
            scr[i] = v1;
            (scr + i)[0x20] = v2;
            v1++;
            v2++;
            i++;
        } while (i < mm);
    }
    DrawCenteredLinesVS(0x149, 0x70);

    gVsCurrentMsgId++;
    Message_DrawLineBG2VS();
    n = gVsMsgLineWidth;
    m = (n + 7) / 8;
    scr = (short *)G2_GetBG2ScrPtr() + 0x820 + (16 - m / 2);
    i = 0;
    if (m > 0) {
        int mm = (n + 7) / 8;
        int d = gVsMsgBg2NextTile;
        int v1 = d - mm * 2 + 0x280;
        int v2 = d - mm + 0x280;
        do {
            scr[i] = v1;
            (scr + i)[0x20] = v2;
            v1++;
            v2++;
            i++;
        } while (i < mm);
    }
    DrawCenteredLinesVS(0x1e9, 0x70);

    gVsMsgLineTiles = (gVsMsgLineTiles << 1);
    gVsCurrentMsgId++;
    Message_DrawCenteredLineVS(0x280, 0x20);
}

void Message::DrawCenteredLinesVS(int p0, int p1) {
    int i;
    int idx = gVsCurrentMsgId;
    char *base = (char *)gVsMessageEntries;
    int n = (p1 >> 3) & 0xff;

    gVsCurrentMsgEntry = (int)(base + idx * 8);
    gVsMsgTextCursor =
        (u8 *)(gVsMessageBankBase + (sizeof(MessageBankHeader) + sizeof(MessageDataSection)) +
               ((MessageInfoSection *)gVsMessageInfoSection)->sectionSize +
               ((MessageEntry *)(base + idx * 8))->textOffset);
    gVsMsgState = MSG_STATE_IDLE;

    do {
        MeasureLineVS(0);
        idx = gVsCurrentMsgId;
        if (idx == 0x13 || idx == 0x15) {
            volatile int li;
            gVsMsgLineIndent = 0xc;
            n = ((gVsMsgLineWidth + 0x13) >> 3) & 0xff;
            {
                int cp = (u32)G2S_GetBG0CharPtr() + 0x4000;
                li = 0;
                MI_CpuFill32((void *)(cp + (gVsMsgLineTiles << 6)), li, n << 6);
            }
            {
                short *scr = (short *)((u32)G2S_GetBG0ScrPtr() + p0 * 2);
                i = 0;
                if (n > 0) {
                    int v1 = (gVsMsgLineTiles << 1) + 0x200;
                    int v2 = n + v1;
                    do {
                        scr[i] = v1;
                        (scr + i)[0x20] = v2;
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
            p0 = (unsigned short)(p0 + 0x40);
        } else {
            volatile int li;
            gVsMsgLineIndent = ((p1 - gVsMsgLineWidth) >> 1);
            {
                int cp = (u32)G2S_GetBG0CharPtr() + 0x4000;
                li = 0;
                MI_CpuFill32((void *)(cp + (gVsMsgLineTiles << 6)), li, n << 6);
            }
            {
                int v1, v2;
                short *scr = (short *)((u32)G2S_GetBG0ScrPtr() + p0 * 2);
                i = 0;
                if (n > 0) {
                    v1 = (gVsMsgLineTiles << 1) + 0x200;
                    v2 = n + v1;
                    do {
                        scr[i] = v1;
                        (scr + i)[0x20] = v2;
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
            p0 = (unsigned short)(p0 + 0x40);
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
    n = ((gVsMsgLineWidth + 7) / 8) << 6;
    {
        int p = (int)G2_GetBG2CharPtr() + ((gVsMsgBg2NextTile + 0x280) << 5);
        li = 0;
        MI_CpuFill32((void *)p, li, n);
    }
    Message::DrawGlyphRunVS(1);
    gVsMsgBg2NextTile = gVsMsgBg2NextTile + (u8)(((gVsMsgLineWidth + 7) / 8) << 1);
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
    n = ((gVsMsgLineWidth + 7) / 8) << 6;
    {
        int p = (u32)G2S_GetBG0CharPtr() + 0x4000 + (gVsMsgLineTiles << 5);
        li = 0;
        MI_CpuFill32((void *)p, li, n);
    }
    {
        int mapAddr = (u32)G2S_GetBG0ScrPtr() + mapPos * 2;
        scr = (short *)(mapAddr + ((unsigned short)((width - ((oldc + 7) / 8)) >> 1)) * 2);
    }
    for (i = 0; i < (gVsMsgLineWidth + 7) / 8; i++) {
        scr[i] = gVsMsgLineTiles + 0x200 + i;
        (&scr[i])[32] = gVsMsgLineTiles + 0x200 + (gVsMsgLineWidth + 7) / 8 + i;
    }
    Message::DrawGlyphRunVS(0);
    gVsMsgLineTiles = gVsMsgLineTiles + (u8)(((gVsMsgLineWidth + 7) / 8) << 1);
}

void Message::DisplayPauseTextVS(unsigned short n) {
    volatile int li;
    volatile unsigned short ls;
    int p, s;
    gVsCurrentMsgId = n;
    gVsMsgLineTiles = 0;
    gVsMsgDrawOnSubBg0 = 1;
    p = (u32)G2S_GetBG0CharPtr() + 0x4000;
    li = 0;
    MI_CpuFill32((void *)p, li, 0x2000);
    s = (u32)G2S_GetBG0ScrPtr();
    ls = MSG_BLANK_TILE;
    MI_CpuFill16((void *)s, ls, 0x800);
    Message_DrawCenteredLineVS(0xc0, 0x20);
    gVsCurrentMsgId = gVsCurrentMsgId + 1;
    Message_DrawCenteredLineVS(0x160, 0x20);
    gVsCurrentMsgId = 0x22;
    Message_DrawCenteredLineVS(0x200, 0x20);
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
    p = (u32)G2S_GetBG0CharPtr() + 0x4000;
    li = 0;
    MI_CpuFill32((void *)p, li, 0x2000);
    s = (u32)G2S_GetBG0ScrPtr();
    ls = MSG_BLANK_TILE;
    MI_CpuFill16((void *)s, ls, 0x800);
    gVsCurrentMsgId = n;
    DrawCenteredLinesVS(0x105, 0xb0);
    gVsCurrentMsgId = 0xf;
    gVsMsgLineTiles = gVsMsgLineTiles << 1;
    Message_DrawCenteredLineVS(0x285, 0xa);
    gVsCurrentMsgId = gVsCurrentMsgId + 1;
    Message_DrawCenteredLineVS(0x291, 0xa);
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
    gVsMsgBoxWinLeft = 0x7f;
    gVsMsgBoxWinTop = 0x87;
    gVsMsgBoxStyle = 0;
    gVsCurrentMsgEntry = (int)((char *)gVsMessageEntries + gVsCurrentMsgId * 8);
    gVsMsgTextCursor =
        (u8 *)(gVsMessageBankBase + (sizeof(MessageBankHeader) + sizeof(MessageDataSection)) +
               ((MessageInfoSection *)gVsMessageInfoSection)->sectionSize +
               ((MessageEntry *)((char *)gVsMessageEntries + gVsCurrentMsgId * 8))->textOffset);
    gVsMsgLineTiles = ((((MessageEntry *)gVsCurrentMsgEntry)->width + 7) / 8);
    gVsMsgBoxCenterX = 0x7f;
    gVsMsgBoxLeft = (((0x20 - (gVsMsgLineTiles + 2)) / 2) * 8);
    gVsMsgBoxCenterY = 0x63;
    gVsMsgBoxTop = (0x64 - (((((MessageEntry *)gVsCurrentMsgEntry)->lineCount * 2 + 1) * 8) / 2));
    gVsMsgBoxWinLeft = 0x7f;
    gVsMsgBoxWinTop = 0x63;
    gVsMsgOpenAnimStep = 0;
    gVsMsgLineIndent = 0;
    gNextActorUpdateMask |= 0x800000;

    {
        void *p = (char *)G2_GetBG3CharPtr() + 0x4000;
        li = 0;
        MI_CpuFill32(p, li, 0x3000);
    }

    {
        void *s = G2_GetBG3ScrPtr();
        ls = 0x37f;
        MI_CpuFill16(s, ls, 0x800);
    }

    scr = (u16 *)G2_GetBG3ScrPtr() + 0x21;
    SetBg3Offset(-gVsMsgBoxLeft, 4 - gVsMsgBoxTop);

    i = 0;
    cols = gVsMsgLineTiles;
    if ((cols * (((MessageEntry *)gVsCurrentMsgEntry)->lineCount) * 2) > 0) {
        last = cols - 1;
        do {
            s32 rem = i % cols;
            scr[rem] = (i + 0x200);
            if (last == rem) {
                scr += 0x20;
            }
            i++;
        } while (i < (cols * (((MessageEntry *)gVsCurrentMsgEntry)->lineCount) * 2));
    }

    t = gVsMsgState;
    if (t < 4) {
        do {
            UpdateVS();
            t = gVsMsgState;
        } while (t < 4);
    }
    gVsMsgStateAfterOpen = t;

    G2_SetBlendBrightness((gMainScreenLayers ^ 0x10) | 0x20, -8);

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
    MI_CpuCopy32(r5, G2_GetBG3CharPtr(), 0x4000);

    r4 = LoadFile(ASSET_D_2D_MARIO_3DFONT_16_16_PAL_NCG_BIN);
    DecompressLZ16(r4, (u8 *)G2_GetBG3CharPtr() + 0x8000);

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
    if (GetOwnerLanguage() == 5) {
        gVsMessageBankBase = (int)&sVsMessagesSpanish;
    } else if (GetOwnerLanguage() == 4) {
        gVsMessageBankBase = (int)&sVsMessagesItalian;
    } else if (GetOwnerLanguage() == 3) {
        gVsMessageBankBase = (int)&sVsMessagesGerman;
    } else if (GetOwnerLanguage() == 2) {
        gVsMessageBankBase = (int)&sVsMessagesFrench;
    } else {
        gVsMessageBankBase = (int)&sVsMessagesEnglish;
    }
    Message::SetTextGlobalsVS();
}
