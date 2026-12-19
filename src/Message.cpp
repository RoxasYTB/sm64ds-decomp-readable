//cpp
/* Message window. The display entry points and the helpers that draw one
 * line into a background.
 *
 * leftovers:
 * - defer_codegen is off so this file emits in source order. The per-function
 *   optimization pragmas are brackets; under deferred codegen they would be
 *   last-wins for the whole file.
 * - Display is the only Message method here that takes this. The others are
 *   static and drive the globals around gMsgBoxOpen.
 * - gMessageEntries is the bank's MessageEntry array (MessageBank.h). Where
 *   indexing it by a runtime index swaps the base and index registers, the
 *   entry is addressed as (char *)gMessageEntries + idx * 8 and read through
 *   a MessageEntry cast.
 *   gCurrentMsgEntry stays u8 * (Message2.cpp spells it so) and is read
 *   back through a MessageEntry cast.
 * - gMsgTextCursor is int here; Message2.cpp reads the same word as u8 *.
 *   The course-name lines set the cursor and then step it past three
 *   leading bytes with `+= 3`, and both stores emit.
 * - Every volatile local here (li / ls, zero / blank and kin) is the value
 *   handed to an MI_CpuFill16 / MI_CpuFill32. The ROM stores each constant
 *   to the stack and loads it back before the call; plain locals fold it,
 *   and by-value, const-reference and the SDK's two-level inline wrappers
 *   do not reproduce the spill either (#821, measured on DisplayBootConfirmText:
 *   0xf0 / 0xfc against 0x108). Kept (#821 r80): getter tried -> a fill-value
 *   accessor taking the local by reference or pointer is 0xf0 too.
 * - IsStarCollected and Message::DisplayText stay local externs. The header
 *   spellings take s8 / u16 and those parameters emit a narrow the ROM does
 *   not have. DisplayText must see this untruncated.
 * - BG pointer getters are the SDK's G2_ / G2S_ functions
 *   (nitro/gx/gx_bgcnt.h). They return void *, so each call site casts
 *   to the type it computes with.
 * - The ROM has no English name for these helpers. The named ones are
 *   read off their bodies and callers; the func_ ones have no evidence yet.
 * - Message::SetTextGlobals opens the file: it is first by address.
 *   dScStage_c::UpdateMessage, the stage's per-frame message
 *   driver, follows it.
 */

#pragma defer_codegen off
#include "types.h"
#include "nitro/hw/registers.h"
#include "Message.h"
#include "GameMode.h"
#include "nitro/gx/g2.h"
#include "SaveData.h"
#include "dScStage_c.h"
#include "Sound.h"
#include "MessageBank.h"
#include "owner_language_ids.h"
#include "nitro/gx/gx_bgcnt.h"
#include "nitro/gx/gx_load.h"
#include "nitro/mi/memory.h"
#include "nitro/gx/gx.h"
#include "sound_data.h"

extern u8 gMainScreenLayers;
extern u8 gSubScreenLayers;
/* The message system's .bss, defined here. mwcc
   sorts a translation unit's .bss objects by ascending size, and this run
   climbs without a drop from the u8 state through the 16-bit words, the
   choice table, the words and pointers, to the two glyph buffers. Its
   readers are this file and Message2.cpp: the two tree files that tile
   one run, with this file carrying
   Message::SetTextGlobals, LoadFont and Message::LoadText as one original
   translation unit. Every object below is reached from more than one of
   them or from outside the run, so all stay global. The address-named
   objects keep their address names. */
/* The message box rectangle, set when a box opens (Message.cpp's layout code):
   gMsgBoxLeft/gMsgBoxTop are its final left and top edges and
   gMsgBoxCenterX/gMsgBoxCenterY its centre. The window registers (WIN0H/WIN0V)
   are written as (edge << 8) | (2 * centre - edge + 1), so the right and bottom
   edges mirror the left and top. gMsgBoxWinLeft/gMsgBoxWinTop are the edges
   the window is drawn with right now: they start at the centre and the
   opening animation walks them out to gMsgBoxLeft/gMsgBoxTop. At runtime the
   next-page arrow sits at (2 * centre x - 6 - left, 2 * centre y + 2 - top),
   by the box's bottom-right corner. */
u8 gMsgBoxWinTop;
u8 gMsgBoxLeft;
u8 gMsgSaving;
u8 gMsgBoxWinLeft;
u8 gMsgLineIndent;
u8 gMsgBoxOpen;
u8 gMsgDialogueActive;
u8 gMsgDrawOnSubBg0;
u8 gMsgScriptCloseRequest;
u8 gMsgClosing;
u8 gMsgBg2NextTile;
u8 gMsgPenXInTile;
u8 gMsgAutoCloseTimer;
u8 gMsgOpenAnimStep;
u8 gMsgChoiceResult;
/* The line a horizontal (mode 1) choice sits on (Message2.cpp). */
u8 gMsgChoiceLine;
u8 gMsgChoiceIndex;
u8 gMsgDrawingCredits;
u8 gMsgChoiceMode;
u8 gLoadedFontKind;
u8 gMsgPageScrolls;
u8 gMsgScrollStep;
u8 gMsgCharCount;
u8 gMsgLineTiles;
u8 gMsgStateAfterOpen;
u8 gMsgLineWidth;
u8 gMsgLineIndex;
u8 gMsgAppendToLine;
u8 gMsgState;
u8 gMsgDrawnLines;
/* The message box's style: the text colour mask (sTextColorMasks[it]), which
   next-page arrow sprite is drawn, and the closing sound (0x21 or 5). The
   Display* entry points set it: 1 for a sign (black arrow), 0 for a character
   talking (white arrow). Under melonDS, flipping it on an open sign box turns
   the arrow white, and on a Toad's box turns it black. */
u8 gMsgBoxStyle;
u8 gMsgBoxCenterY;
u8 gMsgBoxTop;
u8 gMsgBoxCenterX;
s16 gCurrentMsgId;
s16 gMsgChoiceTouchAnchorY;
s16 gMsgChoiceTouchDragY;
u16 gMsgCreditLineTile;
/* Where each choice's cursor goes, recorded by AddChoice (Message2.cpp). The
   bound is the 4-byte slot the object occupies. */
u8 gMsgChoicePositions[4];
/* The message bank pointers Message::SetTextGlobals splits the loaded bank
   into (MessageBank.h describes the sections they point at). */
int gMessageBankHeader;
int gMessageDataSection;
u8 *gCurrentMsgEntry;
/* The text cursor. Message2.cpp reads it as u8 *. */
int gMsgTextCursor;
void *gMsgFontWorkBuffer;
int gMessageBankBase;
int gMsgTextCodeIndex;
s32 gMsgGlyphCount;
MessageEntry *gMessageEntries;
MessageInfoSection *gMessageInfoSection;
u8 gMsgCharWidths[0x3c];
s32 gMsgGlyphBuffer[0x3c0];
extern u8 sDigitGlyphs[];
extern u8 sSmallFontGlyphWidths[];
extern u8 gLevelClearScreenActive;
extern u8 gCurrentStarId;
extern u8 gCollectedStarId;
extern u8 gGameMode;
extern s32 gRunningKuppaScript;
extern s8 gNextSublevel;
extern u32 gNextActorUpdateMask;
extern s32 gFrameStep;
extern "C" {

extern void SetBg1Offset(int a, int b);
extern void SetBg3Offset(int a, int b);
extern void SetSubBg1Offset(int a, int b);
}

extern int IsStarCollected(s32 a, s32 b);
extern "C" int SublevelToLevel(int a);
extern "C" {
extern int GetOwnerLanguage(void);
extern void *LoadFile(int handle);
extern void *Mg_GetWorkBuffer(void);
extern int LoadFileAt(int handle, void *dest);
extern void Deallocate(void *ptr);
extern void DecompressLZ16(void *src, void *dst);
}

namespace Sound {
int ChangeMusicVolume(u32 a, s32 b);
}

void LoadControllerModeText(int param0);
void Message_DrawLineBG2(void);
extern "C" void Message_DrawCenteredLine(int mapPos, int width);

/* Splits the loaded message bank into the pointers the renderer reads; the
   layout it pins is spelled out in MessageBank.h. The VS build's twin is
   Message::SetTextGlobalsVS (word-identical with relocations masked). */
void Message::SetTextGlobals() {
    int bankBase = gMessageBankBase;
    int infoSection = bankBase + MSG_BANK_INFO_OFFSET;
    gMessageBankHeader = bankBase;
    gMessageInfoSection = (MessageInfoSection *)infoSection;
    int dataSection = infoSection + ((MessageInfoSection *)infoSection)->sectionSize;
    gMessageDataSection = dataSection;
    gMessageEntries =
        (MessageEntry *)((u8 *)bankBase + sizeof(MessageBankHeader) + sizeof(MessageInfoSection));
}

void dScStage_c::UpdateMessage() {
    if (gMsgBoxOpen == 0)
        return;

    if (Message::UpdateWindow()) {
        if (gMsgSaving == 0) {
            Message::Update();
            return;
        }

        if (gCurrentMsgId == MSG_SAVING) {
            if (gMsgAutoCloseTimer == MSG_SAVE_AUTO_CLOSE_FRAMES) {
                SaveData::SaveCurrentFile();
            }
            if (gMsgAutoCloseTimer != 0) {
                gMsgAutoCloseTimer -= gFrameStep;
                if (gMsgAutoCloseTimer == 0) {
                    gMsgClosing = 1;
                }
            }
            return;
        }

        if (gMsgAutoCloseTimer != 0) {
            gMsgAutoCloseTimer -= gFrameStep;
            if (gMsgAutoCloseTimer == 0) {
                gMsgClosing = 1;
            }
        }
        return;
    }

    if (gMsgSaving != 0) {
        if (gMsgBoxOpen != 0)
            return;
        if (gCurrentMsgId != MSG_SAVING) {
            gMsgSaving = 0;
            return;
        }
        Message::DisplaySaving(MSG_SAVED);
    }
}

/* DisplayBootConfirmText: its only callers are dScBoot_c's confirm states (message 0x29a,
 * then 0x29b in STATE_OPEN_FINAL_CONFIRM); clears sub BG0 and draws the message centred
 */
void Message::DisplayBootConfirmText(int arg) {
    volatile int li;
    volatile unsigned short ls;
    int p, s;
    gMsgBoxOpen = 0;
    ResetGlobals();
    gMsgDrawOnSubBg0 = 1;
    gMsgLineTiles = 0;
    p = (u32)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET;
    li = 0;
    MI_CpuFill32((void *)p, li, MSG_GLYPH_CHAR_SIZE);
    s = (u32)G2S_GetBG0ScrPtr();
    ls = MSG_BLANK_TILE;
    MI_CpuFill16((void *)s, ls, MSG_SCREEN_SIZE);
    gCurrentMsgId = arg;
    DrawCenteredLines(gCurrentMsgId == MSG_ERASE_ALL_CONFIRM ? MSG_MAP_POS(8, 5) : MSG_MAP_POS(6, 5), 176); /* map row 8 or 6, column 5; a 176-pixel field */
    gCurrentMsgId = MSG_YES;
    gMsgLineTiles = gMsgLineTiles << 1;
    Message_DrawCenteredLine(MSG_MAP_POS(20, 5), 10); /* "yes": row 20, column 5, 10 tiles wide */
    gCurrentMsgId = gCurrentMsgId + 1;
    Message_DrawCenteredLine(MSG_MAP_POS(20, 17), 10); /* "no": row 20, column 17, 10 tiles wide */
}

void Message::DisplaySaveStatusText(unsigned short n)
{
    volatile int li;
    volatile unsigned short ls;
    int p, s;
    gCurrentMsgId = n;
    gMsgBoxOpen = 0;
    ResetGlobals();
    gMsgDrawOnSubBg0 = 1;
    gMsgLineTiles = 0;
    gMsgBg2NextTile = 0;
    p = (u32)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET;
    li = 0;
    MI_CpuFill32((void *)p, li, MSG_GLYPH_CHAR_SIZE);
    s = (u32)G2S_GetBG0ScrPtr();
    ls = MSG_BLANK_TILE;
    MI_CpuFill16((void *)s, ls, MSG_SCREEN_SIZE);
    DrawCenteredLines(MSG_MAP_POS(8, 9), 112); /* map row 8, column 9; a 112-pixel field */
}

void Message::DisplayGameOverText(short a0) {
    volatile unsigned short v;
    volatile int z;
    gCurrentMsgId = a0;
    gMsgBoxOpen = 0;
    ResetGlobals();
    gMsgDrawOnSubBg0 = 1;
    gMsgLineTiles = 0;
    gMsgBg2NextTile = 0;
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
    Message_DrawCenteredLine(MSG_MAP_POS(8, 0), MSG_MAP_COLUMNS); /* row 8 */
    gCurrentMsgId = MSG_GAME_OVER + 1;
    Message_DrawCenteredLine(MSG_MAP_POS(14, 0), MSG_MAP_COLUMNS); /* row 14 */
}

void Message::DisplayLevelClearText(u16 msgID, u8 course) {
    DrawCourseTitle(course);
    gCurrentMsgId = msgID;
    gMsgDrawOnSubBg0 = 1;
    DisplayThreeLines(1);
}

/* DisplayCenteredMessage: sets gCurrentMsgId, resets the globals and calls
 * DrawCenteredLines(0xcf, 0x68); sole caller is DisplayOptionsMenuText
 */
void Message::DisplayCenteredMessage(int msgID) {
    gCurrentMsgId = msgID;
    gMsgBoxOpen = 0;
    ResetGlobals();
    gMsgDrawOnSubBg0 = 1;
    gMsgLineTiles = 0;
    DrawCenteredLines(MSG_MAP_POS(6, 15), 104); /* map row 6, column 15; a 104-pixel field */
}

void Message::DisplayOptionsMenuText(s16 n) {
    volatile int li;
    volatile unsigned short ls;
    int p, s;
    p = (u32)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET;
    li = 0;
    MI_CpuFill32((void *)p, li, MSG_GLYPH_CHAR_SIZE);
    s = (u32)G2S_GetBG0ScrPtr();
    ls = MSG_BLANK_TILE;
    MI_CpuFill16((void *)s, ls, MSG_SCREEN_SIZE);
    DisplayCenteredMessage(n);
    gCurrentMsgId = MSG_OPTIONS_MENU_LINES;
    gMsgDrawnLines = 1;
    DrawCenteredLines(MSG_MAP_POS(12, 15), 40); /* map row 12, column 15; a 40-pixel field */
    gCurrentMsgId = gCurrentMsgId + 1;
    DrawCenteredLines(MSG_MAP_POS(12, 23), 40); /* map row 12, column 23; a 40-pixel field */
    gMsgLineTiles = gMsgLineTiles << 1;
    gCurrentMsgId = MSG_OPTIONS_MENU_FOOTER;
    Message_DrawCenteredLine(MSG_MAP_POS(20, 0), MSG_MAP_COLUMNS); /* row 20 */
}

/* n holds the line's character count, a u8 like gMsgLineWidth it is read from. */
void LoadControllerModeText(int param0) {
    u8 n;
    int m, i;
    short *scr;

    gCurrentMsgId = param0;
    gMsgBoxOpen = 0;
    Message::ResetGlobals();

    gMsgDrawOnSubBg0 = 1;
    gMsgLineTiles = 0;
    gMsgBg2NextTile = 0;
    Message_DrawLineBG2();

    n = gMsgLineWidth;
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

    gCurrentMsgId++;
    Message_DrawLineBG2();
    n = gMsgLineWidth;
    m = MSG_PX_TO_TILES(n);
    scr = (short *)G2_GetBG2ScrPtr() + 0x420 + (MSG_MAP_COLUMNS / 2 - m / 2) /* second line: row 1 of the next 0x400-entry screen block */;
    i = 0;
    if (m > 0) {
        int mm = MSG_PX_TO_TILES(n);
        int d = gMsgBg2NextTile;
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

    gCurrentMsgId++;
    Message_DrawLineBG2();
    n = gMsgLineWidth;
    m = MSG_PX_TO_TILES(n);
    scr = (short *)G2_GetBG2ScrPtr() + 0x820 + (MSG_MAP_COLUMNS / 2 - m / 2) /* third line: row 1 of the screen block after */;
    i = 0;
    if (m > 0) {
        int mm = MSG_PX_TO_TILES(n);
        int d = gMsgBg2NextTile;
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
}

void Message::DisplayControllerModeText(unsigned short n)
{
    volatile int li;
    volatile unsigned short ls;
    int p, s;
    gCurrentMsgId = n;
    gMsgBoxOpen = 0;
    ResetGlobals();
    gMsgDrawOnSubBg0 = 1;
    gMsgLineTiles = 0;
    gMsgBg2NextTile = 0;
    p = (u32)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET;
    li = 0;
    MI_CpuFill32((void *)p, li, MSG_GLYPH_CHAR_SIZE);
    s = (u32)G2S_GetBG0ScrPtr();
    ls = MSG_BLANK_TILE;
    MI_CpuFill16((void *)s, ls, MSG_SCREEN_SIZE);
    DrawCenteredLines(MSG_MAP_POS(5, 9), 112); /* map row 5, column 9; a 112-pixel field */
    gCurrentMsgId = gCurrentMsgId + 1;
    DrawCenteredLines(MSG_MAP_POS(10, 9), 112); /* map row 10, column 9; 112 pixels */
    gCurrentMsgId = gCurrentMsgId + 1;
    DrawCenteredLines(MSG_MAP_POS(15, 9), 112); /* map row 15, column 9; 112 pixels */
    gMsgLineTiles = gMsgLineTiles << 1;
    gCurrentMsgId = gCurrentMsgId + 1;
    Message_DrawCenteredLine(MSG_MAP_POS(20, 0), MSG_MAP_COLUMNS); /* row 20 */
}

void Message::DrawCenteredLines(int p0, int p1) {
    volatile int li;
    int i;
    int idx = gCurrentMsgId;
    char *base = (char *)gMessageEntries;
    int n = (u8)(p1 >> 3); /* the field's width in tiles */
    gCurrentMsgEntry = (u8 *)(base + idx * 8);
    gMsgTextCursor = gMessageBankBase + MSG_BANK_TEXT_OFFSET + gMessageInfoSection->sectionSize +
                    ((MessageEntry *)(base + idx * 8))->textOffset;
    gMsgState = MSG_STATE_IDLE;
    do {
        MeasureLine(0);
        gMsgLineIndent = (p1 - gMsgLineWidth) >> 1;
        {
            int cp = (u32)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET;
            li = 0;
            MI_CpuFill32((void *)(cp + (gMsgLineTiles << 6)), li, n << 6);
        }
        {
            short *scr = (short *)((u32)G2S_GetBG0ScrPtr() + p0 * 2);
            for (i = 0; i < n; i++) {
                scr[i] = (gMsgLineTiles << 1) + MSG_GLYPH_FIRST_TILE + i;
                (scr + i)[MSG_MAP_COLUMNS] = n + ((gMsgLineTiles << 1) + MSG_GLYPH_FIRST_TILE) + i;
            }
        }
        Message::LayoutLine();
        DrawLine(n);
        gMsgDrawnLines = 1;
        gMsgLineTiles = gMsgLineTiles + n;
        p0 = (unsigned short)(p0 + MSG_MAP_COLUMNS * 2);
    } while (gMsgState != MSG_STATE_WAIT_CLOSE);
    gMsgState = MSG_STATE_IDLE;
}

/* Lays out the current message line into the main BG2 tiles at
   gMsgBg2NextTile and advances it. The caller writes the screen map. */
void Message_DrawLineBG2(void) {
    volatile int li;
    int n;
    int idx = gCurrentMsgId;
    char *base = (char *)gMessageEntries;
    gCurrentMsgEntry = (u8 *)(base + idx * 8);
    gMsgTextCursor = gMessageBankBase + MSG_BANK_TEXT_OFFSET + gMessageInfoSection->sectionSize +
                    ((MessageEntry *)(base + idx * 8))->textOffset;
    Message::MeasureLine(1);
    gMsgLineIndent = 0;
    n = (MSG_PX_TO_TILES(gMsgLineWidth)) << 6;
    {
        int p = (int)G2_GetBG2CharPtr() + ((gMsgBg2NextTile + MSG_GLYPH_SECOND_BLOCK_TILE) << 5);
        li = 0;
        MI_CpuFill32((void *)p, li, n);
    }
    Message::DrawGlyphRun(1);
    gMsgBg2NextTile = gMsgBg2NextTile + (u8)((MSG_PX_TO_TILES(gMsgLineWidth)) << 1);
}

/* Lays out the current message line on the sub screen's BG0, centred in a
   field width tiles wide that starts at map entry mapPos. Whole tiles of
   the centring go into the map position; the remaining pixels go into
   gMsgLineIndent as a shift. The line takes the next character tiles after
   gMsgLineTiles, two map rows per line. */
extern "C" void Message_DrawCenteredLine(int mapPos, int width) {
    volatile int zero;
    int bytes;
    u8 *p;
    int i;
    int idx = gCurrentMsgId;
    char *base = (char *)gMessageEntries;
    u16 *map;
    int col;
    int old;

    gCurrentMsgEntry = (u8 *)(base + idx * 8);
    gMsgTextCursor = gMessageBankBase + MSG_BANK_TEXT_OFFSET + gMessageInfoSection->sectionSize +
                    ((MessageEntry *)(base + idx * 8))->textOffset;
    Message::MeasureLine(1);
    old = gMsgLineWidth;
    gMsgLineIndent = ((width * 8 - old) & 0xf) >> 1;
    gMsgLineWidth = old + gMsgLineIndent;
    bytes = MSG_PX_TO_TILES(gMsgLineWidth) * 0x40;
    p = (u8 *)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET + (gMsgLineTiles << 5);
    col = width - MSG_PX_TO_TILES(old);
    zero = 0;
    MI_CpuFill32(p, zero, bytes);
    map = (u16 *)G2S_GetBG0ScrPtr() + mapPos + (u16)(col >> 1);
    for (i = 0; i < MSG_PX_TO_TILES(gMsgLineWidth); i++) {
        map[i] = gMsgLineTiles + MSG_GLYPH_FIRST_TILE + i;
        (&map[i])[MSG_MAP_COLUMNS] = gMsgLineTiles + MSG_GLYPH_FIRST_TILE + MSG_PX_TO_TILES(gMsgLineWidth) + i;
    }

    Message::DrawGlyphRun(0);
    gMsgLineTiles += (u8)(MSG_PX_TO_TILES(gMsgLineWidth) * 2);
}

/* Lays out the pause and level-clear titles on BG3. Each line is rendered
   into the next run of character tiles from 0x200 (the 0x100 tiles cleared
   below; 0x2ff, the last, is the blank the map is filled with) and centred
   in the 32-column map, two tile rows per line, from row 4. Which lines
   appear depends on the course and on gLevelClearScreenActive. A main course
   (course < 15) gets its number line, the course name and the star line.
   The star line leads with glyph 0xf0 when the star is collected or
   gLevelClearScreenActive is set, and with 0xf1 otherwise. */
void Message::DrawCourseTitle(u32 course) {
    u16 tile = MSG_GLYPH_FIRST_TILE;
    u16 mapPos = MSG_MAP_POS(4, 0); /* the first line is at row 4 */
    /* The fill values go through the stack, as the cartridge does. */
    volatile u16 blank;
    volatile s32 zero;
    volatile s32 zeroGlyphs;

    gMsgBoxOpen = 0;
    ResetGlobals();
    gMsgLineTiles = 0;
    gMsgLineIndent = 0;

    {
        void *pa = (char *)G2_GetBG3CharPtr() + MSG_GLYPH_CHAR_OFFSET;
        zero = 0;
        MI_CpuFill32(pa, zero, MSG_GLYPH_CHAR_SIZE);
    }
    {
        void *pb = G2_GetBG3ScrPtr();
        blank = MSG_BLANK_TILE;
        MI_CpuFill16(pb, blank, MSG_SCREEN_SIZE);
    }
    SetBg3Offset(0, 0);

    if (course < MSG_NUM_MAIN_COURSES) {
        MessageEntry *ep = &gMessageEntries[MSG_COURSE_LABEL];
        s32 base;
        s32 num;
        s32 n;
        s32 i;
        u16 *p;

        gCurrentMsgEntry = (u8 *)ep;
        base = gMessageBankBase + MSG_BANK_TEXT_OFFSET + gMessageInfoSection->sectionSize;
        gMsgTextCursor = base + ep->textOffset;
        Message::LayoutLine();
        Message::AddChar(MSG_CHAR_SPACER);

        num = (u8)(course + 1);
        if (num / 10 != 0) /* the tens digit, unless zero */
            Message::AddChar(sDigitGlyphs[num / 10]); /* tens digit */
        Message::AddChar(sDigitGlyphs[num % 10]); /* units digit */

        gMsgLineTiles = MSG_PX_TO_TILES(gMsgLineWidth);
        DrawLine(gMsgLineTiles);
        gMsgDrawnLines = 1;
        n = gMsgLineTiles;
        p = (u16 *)G2_GetBG3ScrPtr() + (mapPos + ((MSG_MAP_COLUMNS - n) >> 1));
        for (i = 0; i < n; i++) {
            p[i] = (tile + i);
            (p + i)[MSG_MAP_COLUMNS] = (n + (tile + i));
        }
        mapPos += MSG_MAP_COLUMNS * 2;
        tile += (u16)(n * 2);
    }

    if (gLevelClearScreenActive != 0 && course < MSG_FIRST_SECRET_COURSE || gLevelClearScreenActive == 0) {
        s32 n;
        s32 t;
        u16 *p;
        s32 i;

        if (gLevelClearScreenActive != 0 && course >= MSG_NUM_MAIN_COURSES)
            mapPos = MSG_MAP_POS(8, 0); /* row 8 */ /* the secret course's line goes lower */
        else if (course >= MSG_NUM_MAIN_COURSES)
            mapPos = MSG_MAP_POS(10, 0); /* row 10 */

        gMsgLineIndent = 0;
        gMsgCharCount = 0;
        gCurrentMsgEntry = (u8 *)((char *)gMessageEntries + (course + MSG_COURSE_NAMES) * 8);
        {
            s32 sum =
                gMessageBankBase + MSG_BANK_TEXT_OFFSET + gMessageInfoSection->sectionSize +
                ((MessageEntry *)((char *)gMessageEntries + (course + MSG_COURSE_NAMES) * 8))->textOffset;
            gMsgTextCursor = sum;
            gMsgTextCursor += MSG_COURSE_NAME_SKIP_BYTES;
        }
        Message::LayoutLine();

        n = (u8)(MSG_PX_TO_TILES(gMsgLineWidth));
        DrawLine(n);
        p = (u16 *)G2_GetBG3ScrPtr() + (mapPos + ((MSG_MAP_COLUMNS - n) >> 1));
        /* The counter is set up behind the loop's entry test, as written
           here; a for loop starts it ahead of the test (10 words differ). */
        i = 0;
        if (i < n) {
            t = tile;
            do {
                p[i] = t;
                (p + i)[MSG_MAP_COLUMNS] = (n + t);
                t++;
                i++;
            } while (i < n);
        }
        gMsgLineTiles += n;
        gMsgDrawnLines = 1;
        tile += (u16)(n * 2);
        mapPos += MSG_MAP_COLUMNS * 2;
    }

    if (course < MSG_NUM_MAIN_COURSES || gLevelClearScreenActive != 0 && (course < MSG_NUM_MAIN_COURSES || course >= MSG_FIRST_SECRET_COURSE)) {
        s32 n;
        s32 t;
        u16 *p;
        s32 i;

        zeroGlyphs = 0;
        gMsgLineIndent = 0;
        gMsgPenXInTile = 0;
        gMsgGlyphCount = 0;
        gMsgCharCount = 0;
        gMsgLineWidth = 0;
        MI_CpuFill32(gMsgGlyphBuffer, zeroGlyphs, sizeof(gMsgGlyphBuffer));
        gMsgAppendToLine = 1;
        if (IsStarCollected(course, gCurrentStarId) || gLevelClearScreenActive != 0)
            Message::AddChar(MSG_CHAR_STAR);
        else
            Message::AddChar(MSG_CHAR_STAR_EMPTY);
        gMsgLineIndent += sSmallFontGlyphWidths[MSG_CHAR_STAR];
        Message::AddChar(MSG_CHAR_SPACER);
        gMsgLineIndent += sSmallFontGlyphWidths[MSG_CHAR_SPACER];
        if (course < MSG_NUM_MAIN_COURSES) {
            if (gLevelClearScreenActive != 0) {
                s32 off = course * MSG_STARS_PER_COURSE + MSG_STAR_NAMES;
                gCurrentMsgEntry = (u8 *)&gMessageEntries[off + gCollectedStarId];
            } else {
                s32 off = course * MSG_STARS_PER_COURSE + MSG_STAR_NAMES;
                gCurrentMsgEntry = (u8 *)&gMessageEntries[off + gCurrentStarId];
            }
            mapPos = MSG_MAP_POS(10, 0); /* row 10 */
        } else {
            gCurrentMsgEntry = (u8 *)&gMessageEntries[MSG_STAR_LINE_NON_MAIN];
            mapPos = MSG_MAP_POS(8, 0); /* row 8 */
        }
        {
            s32 base = gMessageBankBase + MSG_BANK_TEXT_OFFSET + gMessageInfoSection->sectionSize;
            gMsgTextCursor = base + ((MessageEntry *)gCurrentMsgEntry)->textOffset;
        }
        Message::LayoutLine();
        gMsgLineIndent = 0;

        n = (u8)(MSG_PX_TO_TILES(gMsgLineWidth));
        DrawLine(n);
        p = (u16 *)G2_GetBG3ScrPtr() + (mapPos + ((MSG_MAP_COLUMNS - n) >> 1));
        i = 0;
        if (i < n) {
            t = tile;
            do {
                p[i] = t;
                (p + i)[MSG_MAP_COLUMNS] = (n + t);
                t++;
                i++;
            } while (i < n);
        }
        gMsgLineTiles += n;
        gMsgDrawnLines = 1;
        tile += (u16)(n * 2);
        mapPos += MSG_MAP_COLUMNS * 2;
    }

    if (gLevelClearScreenActive != 0) {
        s32 n;
        u16 *p;
        s32 i;

        if (course < MSG_NUM_MAIN_COURSES || course >= MSG_FIRST_SECRET_COURSE)
            gCurrentMsgEntry = (u8 *)&gMessageEntries[MSG_CLEAR_LINE];
        else
            gCurrentMsgEntry = (u8 *)&gMessageEntries[MSG_CLEAR_LINE_BOWSER_EX];
        gMsgAppendToLine = 0;
        {
            s32 base = gMessageBankBase + MSG_BANK_TEXT_OFFSET + gMessageInfoSection->sectionSize;
            gMsgTextCursor = base + ((MessageEntry *)gCurrentMsgEntry)->textOffset;
        }
        Message::LayoutLine();

        n = (u8)(MSG_PX_TO_TILES(gMsgLineWidth));
        DrawLine(n);
        p = (u16 *)G2_GetBG3ScrPtr() + (mapPos + ((MSG_MAP_COLUMNS - n) >> 1));
        for (i = 0; i < n; i++) {
            p[i] = (tile + i);
            (p + i)[MSG_MAP_COLUMNS] = (n + (tile + i));
        }
        gMsgLineTiles += n;
        gMsgDrawnLines = 1;
        return;
    }

    if (course >= MSG_NUM_MAIN_COURSES)
        return;

    gMsgAppendToLine = 0;
    {
        MessageEntry *ep = &gMessageEntries[MSG_COURSE_SUBTITLE];
        s32 base;
        s32 n;
        u16 *p;
        s32 i;

        gCurrentMsgEntry = (u8 *)ep;
        base = gMessageBankBase + MSG_BANK_TEXT_OFFSET + gMessageInfoSection->sectionSize;
        gMsgTextCursor = base + ep->textOffset;
        Message::LayoutLine();

        n = (u8)(MSG_PX_TO_TILES(gMsgLineWidth));
        DrawLine(n);
        p = (u16 *)G2_GetBG3ScrPtr() + ((u16)(mapPos + MSG_MAP_COLUMNS * 2) + ((MSG_MAP_COLUMNS - n) >> 1));
        for (i = 0; i < n; i++) {
            p[i] = (tile + i);
            (p + i)[MSG_MAP_COLUMNS] = (n + (tile + i));
        }
    }
}

void Message::DisplayPauseText(unsigned short n, unsigned char b)
{
    volatile int li;
    volatile unsigned short ls;
    int p, s;
    DrawCourseTitle(b);
    gCurrentMsgId = n;
    gMsgLineTiles = 0;
    gMsgDrawOnSubBg0 = 1;
    p = (u32)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET;
    li = 0;
    MI_CpuFill32((void *)p, li, MSG_GLYPH_CHAR_SIZE);
    s = (u32)G2S_GetBG0ScrPtr();
    ls = MSG_BLANK_TILE;
    MI_CpuFill16((void *)s, ls, MSG_SCREEN_SIZE);
    Message_DrawCenteredLine(MSG_MAP_POS(4, 0), MSG_MAP_COLUMNS); /* row 4 */
    gCurrentMsgId = gCurrentMsgId + 1;
    Message_DrawCenteredLine(MSG_MAP_POS(19, 0), MSG_MAP_COLUMNS); /* row 19 */
    gCurrentMsgId = gCurrentMsgId + 1;
    Message_DrawCenteredLine(MSG_MAP_POS(9, 0), MSG_MAP_COLUMNS); /* row 9 */
    gCurrentMsgId = MSG_PAUSE_TEXT_C;
    Message_DrawCenteredLine(MSG_MAP_POS(14, 0), MSG_MAP_COLUMNS); /* row 14 */
}

void Message::DisplayDontSaveText(unsigned short n)
{
    volatile int li;
    volatile unsigned short ls;
    int p, s;
    gMsgBoxOpen = 0;
    ResetGlobals();
    gMsgDrawOnSubBg0 = 1;
    gMsgLineTiles = 0;
    p = (u32)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET;
    li = 0;
    MI_CpuFill32((void *)p, li, MSG_GLYPH_CHAR_SIZE);
    s = (u32)G2S_GetBG0ScrPtr();
    ls = MSG_BLANK_TILE;
    MI_CpuFill16((void *)s, ls, MSG_SCREEN_SIZE);
    gCurrentMsgId = n;
    DrawCenteredLines(MSG_MAP_POS(8, 5), 176); /* map row 8, column 5; a 176-pixel field */
    gCurrentMsgId = MSG_YES;
    gMsgLineTiles = gMsgLineTiles << 1;
    Message_DrawCenteredLine(MSG_MAP_POS(20, 5), 10); /* "yes": row 20, column 5, 10 tiles wide */
    gCurrentMsgId = gCurrentMsgId + 1;
    Message_DrawCenteredLine(MSG_MAP_POS(20, 17), 10); /* "no": row 20, column 17, 10 tiles wide */
}

/* DisplayThreeLines: clears sub BG0 and draws three centred lines in two possible orders
 * (arg 0: 0x160, 0x200, 0xc0; otherwise 0xc0, 0x160, 0x200), bumping gCurrentMsgId between
 * them; DisplayLevelClearText calls it with 1
 */
void Message::DisplayThreeLines(int arg) {
    volatile int li;
    volatile unsigned short ls;
    int p, s;
    p = (u32)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET;
    li = 0;
    MI_CpuFill32((void *)p, li, MSG_GLYPH_CHAR_SIZE);
    s = (u32)G2S_GetBG0ScrPtr();
    ls = MSG_BLANK_TILE;
    MI_CpuFill16((void *)s, ls, MSG_SCREEN_SIZE);
    if (arg == 0) {
        Message_DrawCenteredLine(MSG_MAP_POS(11, 0), MSG_MAP_COLUMNS); /* row 11 */
        gCurrentMsgId = gCurrentMsgId + 1;
        Message_DrawCenteredLine(MSG_MAP_POS(16, 0), MSG_MAP_COLUMNS); /* row 16 */
        gCurrentMsgId = gCurrentMsgId + 1;
        Message_DrawCenteredLine(MSG_MAP_POS(6, 0), MSG_MAP_COLUMNS); /* row 6 */
    } else {
        Message_DrawCenteredLine(MSG_MAP_POS(6, 0), MSG_MAP_COLUMNS); /* row 6 */
        gCurrentMsgId = gCurrentMsgId + 1;
        Message_DrawCenteredLine(MSG_MAP_POS(11, 0), MSG_MAP_COLUMNS); /* row 11 */
        gCurrentMsgId = gCurrentMsgId + 1;
        Message_DrawCenteredLine(MSG_MAP_POS(16, 0), MSG_MAP_COLUMNS); /* row 16 */
    }
}

void Message::DisplaySaveMenuText(u16 msgID)
{
    gCurrentMsgId = msgID;
    gMsgBoxOpen = 0;
    ResetGlobals();
    gMsgLineTiles = 0;
    gMsgDrawOnSubBg0 = 1;
    DisplayThreeLines(0);
}

void Message::DisplayText(int t) {
    volatile int li;
    volatile unsigned short ls;
    int idx;
    int p, s;
    int i;
    u16 *map;
    int cnt, mapPos;
    int base;

    gCurrentMsgId = t;
    gMsgBoxOpen = 0;
    ResetGlobals();

    base = gMessageBankBase;
    idx = gCurrentMsgId;
    gMsgBoxStyle = 1;
    gMsgDrawnLines = 0;
    gMsgDrawOnSubBg0 = 0;
    gMsgLineTiles = 0;
    gCurrentMsgEntry = (u8 *)((char *)gMessageEntries + idx * 8);
    gMsgTextCursor = base + MSG_BANK_TEXT_OFFSET + gMessageInfoSection->sectionSize +
                    ((MessageEntry *)((char *)gMessageEntries + idx * 8))->textOffset;

    p = (int)G2_GetBG3CharPtr() + MSG_GLYPH_CHAR_OFFSET;
    li = 0;
    MI_CpuFill32((void *)p, li, MSG_GLYPH_CHAR_SIZE);

    s = (int)G2_GetBG3ScrPtr();
    ls = MSG_BLANK_TILE;
    MI_CpuFill16((void *)s, ls, MSG_SCREEN_SIZE);

    if (t != MSG_STAR_NAMES) {
        MeasureLine(0);
        gMsgLineTiles = (MSG_PX_TO_TILES(gMsgLineWidth));
        gMsgLineIndent = 0;
        mapPos = MSG_MAP_POS(8, 7); /* the title's line, row 8 column 7 */
    } else {
        gMsgTextCursor += MSG_COURSE_NAME_SKIP_BYTES;
        MeasureLine(0);
        gMsgLineIndent = ((176 - gMsgLineWidth) >> 1); /* centred in 176 pixels */
        gMsgLineTiles = 22; /* the 176-pixel field is 22 tiles wide */
        gMsgPenXInTile = gMsgLineIndent & MSG_TILE_PX_MASK;
        mapPos = MSG_MAP_POS(8, 5); /* row 8, column 5 */
    }

    map = (u16 *)G2_GetBG3ScrPtr() + mapPos;
    cnt = gMsgLineTiles;
    for (i = 0; i < cnt; i++) {
        u16 *lower = map + MSG_MAP_COLUMNS;
        map[i] = (i + MSG_GLYPH_FIRST_TILE);
        lower[i] = (i + MSG_GLYPH_FIRST_TILE + cnt);
    }

    LayoutLine();
    DrawLine(gMsgLineTiles);
}

void Message::Display(unsigned int msg)
{
    volatile int li;
    volatile unsigned short ls;
    volatile int li2;
    volatile unsigned short ls2;
    int p, s;
    gMsgBoxOpen = 0;
    ResetGlobals();
    p = (int)G2_GetBG3CharPtr() + MSG_GLYPH_CHAR_OFFSET;
    li = 0;
    MI_CpuFill32((void *)p, li, MSG_GLYPH_CHAR_SIZE);
    s = (int)G2_GetBG3ScrPtr();
    ls = MSG_BLANK_TILE;
    MI_CpuFill16((void *)s, ls, MSG_SCREEN_SIZE);
    DisplayText(msg);
    gCurrentMsgId = MSG_PAUSE_TEXT_A;
    gMsgBoxStyle = 0;
    gMsgDrawOnSubBg0 = 1;
    gMsgLineTiles = 0;
    p = (u32)G2S_GetBG0CharPtr() + MSG_GLYPH_CHAR_OFFSET;
    li2 = 0;
    MI_CpuFill32((void *)p, li2, MSG_GLYPH_CHAR_SIZE);
    s = (u32)G2S_GetBG0ScrPtr();
    ls2 = MSG_BLANK_TILE;
    MI_CpuFill16((void *)s, ls2, MSG_SCREEN_SIZE);
    Message_DrawCenteredLine(MSG_MAP_POS(5, 0), MSG_MAP_COLUMNS); /* row 5 */
    gCurrentMsgId = MSG_PAUSE_TEXT_B;
    Message_DrawCenteredLine(MSG_MAP_POS(10, 0), MSG_MAP_COLUMNS); /* row 10 */
    gCurrentMsgId = MSG_PAUSE_TEXT_C;
    Message_DrawCenteredLine(MSG_MAP_POS(15, 0), MSG_MAP_COLUMNS); /* row 15 */
    gCurrentMsgId = MSG_PAUSE_TEXT_D;
    Message_DrawCenteredLine(MSG_MAP_POS(20, 0), MSG_MAP_COLUMNS); /* row 20 */
}

void Message::DisplayStarNameForStarSelect(unsigned int msg)
{
    volatile int li;
    int p;
    int idx;
    u16* q;
    int i;

    gCurrentMsgId = (msg + (SublevelToLevel(gNextSublevel) * MSG_STARS_PER_COURSE + (MSG_STAR_NAMES + 1)));
    gMsgBoxOpen = 0;
    ResetGlobals();

    idx = gCurrentMsgId;
    gMsgDrawnLines = 2; // the value gMsgDrawnLines starts at when a message opens
    gMsgBoxStyle = 1;
    gCurrentMsgEntry = (u8 *)((char *)gMessageEntries + idx * 8);
    gMsgTextCursor = gMessageBankBase + MSG_BANK_TEXT_OFFSET + gMessageInfoSection->sectionSize +
                    ((MessageEntry *)((char *)gMessageEntries + idx * 8))->textOffset;
    MeasureLine(0);

    gMsgLineIndent = (MSG_SCREEN_WIDTH - gMsgLineWidth) / 2;
    gMsgLineTiles = MSG_MAP_COLUMNS;

    p = (int)G2_GetBG3CharPtr() + 0x5000; /* the tiles from MSG_GLYPH_SECOND_BLOCK_TILE on */
    li = 0;
    MI_CpuFill32((void *)p, li, 0x800); /* 64 tiles: the strip's two map rows */

    q = (u16 *)G2_GetBG3ScrPtr() + 0xc0; /* map row 6 */
    for (i = 0; i < 64; i++) { /* two map rows */
        q[i] = (i + MSG_GLYPH_SECOND_BLOCK_TILE);
    }

    LayoutLine();
    DrawLine(gMsgLineTiles);
}

/* Shows the course name on the star-select screen (message base + 0x196)
   on BG3, centred across the screen in a two-row strip of map entries.
   Main courses (message < 0x1a5) also get a second line, message 0x28e,
   centred in 0xd2 pixels. */
void Message::DisplayCourseNameForStarSelect(u32 base)
{
    volatile unsigned short blank;
    volatile int zero;
    volatile int zero2;
    int idx;
    int sum;
    u16 *map;
    int i;
    int j;

    gCurrentMsgId = (base + MSG_COURSE_NAMES);
    gMsgBoxOpen = 0;
    ResetGlobals();

    idx = gCurrentMsgId;
    gCurrentMsgEntry = (u8 *)((char *)gMessageEntries + idx * 8);
    sum = gMessageBankBase + MSG_BANK_TEXT_OFFSET + gMessageInfoSection->sectionSize +
          ((MessageEntry *)((char *)gMessageEntries + idx * 8))->textOffset;
    gMsgTextCursor = sum;
    gMsgTextCursor += MSG_COURSE_NAME_SKIP_BYTES;
    MeasureLine(0);

    gMsgLineIndent = ((MSG_SCREEN_WIDTH - gMsgLineWidth) / 2);
    gMsgLineTiles = MSG_MAP_COLUMNS;

    {
        void *chars = (char *)G2_GetBG3CharPtr() + MSG_GLYPH_CHAR_OFFSET;
        zero = 0;
        MI_CpuFill32(chars, zero, MSG_GLYPH_CHAR_SIZE);
    }
    {
        void *scr = G2_GetBG3ScrPtr();
        blank = MSG_BLANK_TILE;
        MI_CpuFill16(scr, blank, MSG_SCREEN_SIZE);
    }

    if (gCurrentMsgId >= MSG_COURSE_NAMES + MSG_NUM_MAIN_COURSES) {
        gMsgBoxStyle = 0;
        map = (u16 *)G2_GetBG3ScrPtr() + 0x200; /* map row 16 */
    } else {
        gMsgBoxStyle = 1;
        map = (u16 *)G2_GetBG3ScrPtr() + 0x260; /* map row 19 */
    }
    for (i = 0; i < 64; i++) /* two map rows */
        map[i] = i + MSG_GLYPH_FIRST_TILE;

    SetSubBg1Offset(0, 0);
    LayoutLine();
    DrawLine(gMsgLineTiles);

    if (gCurrentMsgId >= MSG_COURSE_NAMES + MSG_NUM_MAIN_COURSES)
        return;

    gMsgDrawnLines = 1;
    {
        MessageEntry *e = &gMessageEntries[MSG_COURSE_SUBTITLE];
        gCurrentMsgEntry = (u8 *)e;
        sum = gMessageBankBase + MSG_BANK_TEXT_OFFSET;
        sum += gMessageInfoSection->sectionSize;
        sum += e->textOffset;
        gMsgTextCursor = sum;
    }
    MeasureLine(0);

    gMsgLineIndent = ((210 - gMsgLineWidth /* centred in 210 pixels */) / 2);
    gMsgLineTiles = MSG_MAP_COLUMNS;

    {
        void *chars = (u8 *)G2_GetBG3CharPtr() + 0x4800; /* 0x800 bytes before the second block of glyph tiles */
        zero2 = 0;
        MI_CpuFill32(chars, zero2, 0x800); /* clears the 64 tiles of the subtitle strip */
    }

    map = (u16 *)G2_GetBG3ScrPtr() + 0x120; /* map row 9 */
    for (j = 0; j < 64; j++) /* two map rows */
        map[j] = j + 0x240 /* the tiles at 0x4800 */;

    LayoutLine();
    DrawLine(gMsgLineTiles);
}

void Message::ResetGlobals(void) {
    gMsgDrawnLines = 0;
    gMsgLineIndex = 0;
    gMsgPageScrolls = 0;
    gMsgChoiceMode = 0;
    gMsgState = MSG_STATE_LAYOUT;
    gMsgChoiceIndex = 0;
    gMsgChoiceResult = 0;
    gMsgAppendToLine = 0;
    gMsgBoxStyle = 0;
    gMsgDrawOnSubBg0 = 0;
    gMsgSaving = 0;
    gMsgAutoCloseTimer = 0;
    gMsgLineTiles = 0;
    gMsgLineIndent = 0;
    gMsgScriptCloseRequest = 0;
    gMsgDrawingCredits = 0;
    gMsgClosing = 0;
}

void Message::DisplaySaving(unsigned short n)
{
    volatile int zero;
    volatile unsigned short blank;
    u16 *map;
    int i;
    int cols;
    int rem;
    int idx;
    unsigned tiles;
    MessageEntry *base;
    MessageEntry *entry;

    gCurrentMsgId = n;
    ResetGlobals();

    gMsgAutoCloseTimer = MSG_SAVE_AUTO_CLOSE_FRAMES;
    gMsgBoxOpen = 1;
    gMsgSaving = 1;
    gMsgBoxWinLeft = MSG_BOX_OPEN_FROM_X;
    gMsgBoxWinTop = MSG_BOX_OPEN_FROM_Y;
    gMsgBoxStyle = 0;
    Sound_PlayBank2_2D(NCS_SE_SYS_WIN_OPEN);

    idx = gCurrentMsgId;
    base = gMessageEntries;
    entry = (MessageEntry *)((char *)base + idx * 8);
    gCurrentMsgEntry = (u8 *)entry;
    gMsgTextCursor = gMessageBankBase + MSG_BANK_TEXT_OFFSET + gMessageInfoSection->sectionSize +
                    ((MessageEntry *)((char *)base + idx * 8))->textOffset;

    tiles = entry->width / 8;
    gMsgLineTiles = ((int)(tiles * 9 + 7) / 8); /* an eighth wider than the text */
    gMsgBoxLeft = ((MSG_MAP_COLUMNS - (gMsgLineTiles + MSG_BOX_BORDER_TILES)) / 2 * 8);
    gMsgBoxCenterX = MSG_SCREEN_CENTER_X;
    gMsgBoxCenterY = 0x43; /* centre y of the saving box, px */
    gMsgBoxTop = (0x44 - /* top edge of the saving box, px */ (entry->lineCount * 2 + 1) * 8 / 2);
    gMsgBoxWinLeft = MSG_SCREEN_CENTER_X;
    gMsgBoxWinTop = 0x43; /* the window opens from the box's centre y */
    gMsgOpenAnimStep = 0;
    gMsgLineIndent = 0;

    {
        void *chars = (u8 *)G2_GetBG3CharPtr() + MSG_GLYPH_CHAR_OFFSET;
        zero = 0;
        MI_CpuFill32(chars, zero, MSG_GLYPH_CHAR_SIZE);
    }
    {
        void *scr = G2_GetBG3ScrPtr();
        blank = MSG_BLANK_TILE;
        MI_CpuFill16(scr, blank, MSG_SCREEN_SIZE);
    }

    map = (u16 *)G2_GetBG3ScrPtr() + MSG_MAP_POS(1, 1); /* inside the box's border */
    SetBg3Offset(-gMsgBoxLeft, 4 - gMsgBoxTop); /* BG3 scroll, px: the box left, and the box top less 4 */

    cols = gMsgLineTiles;
    for (i = 0; i < cols * ((MessageEntry *)gCurrentMsgEntry)->lineCount * 2; i++) {
        rem = i % cols;
        map[rem] = (u16)(i + MSG_GLYPH_FIRST_TILE);
        if (cols - 1 == rem)
            map += MSG_MAP_COLUMNS;
    }

    while (gMsgState < MSG_STATE_FIRST_WAITING)
        Message::Update();

    {
        int b = gMainScreenLayers | GX_BLEND_PLANEMASK_BD;
        gNextActorUpdateMask |= 0x80000000u; /* ACTOR_UPDATE_MASK_MESSAGE */
        G2_SetBlendBrightness(b, -8); /* darken by 8/16 */
    }

    {
        u8 planes = gMainScreenLayers;
        G2_SetWnd0InsidePlane(planes | GX_WND_PLANEMASK_BG3, 1);
        G2_SetWndOutsidePlane(GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 |
                                  GX_WND_PLANEMASK_OBJ,
                              0);
    }

    G2_SetWnd0Position(gMsgBoxWinLeft, gMsgBoxWinTop, gMsgBoxCenterX * 2 - gMsgBoxWinLeft + 1,
                       gMsgBoxCenterY * 2 - gMsgBoxWinTop + 1);
    GX_SetVisibleWnd(GX_WNDMASK_W0);
    gMainScreenLayers |= DISPLAY_LAYER_BG3;
    GX_SetVisiblePlane(gMainScreenLayers);
}

/* CloseDemoMessage: clears DISPLAY_LAYER_BG3 from gMainScreenLayers; daDemo_c's script op
 * calls it when the message box's opacity has faded to 0 (the counterpart of
 * OpenDemoMessage)
 */
void Message::CloseDemoMessage(void) {
    gMainScreenLayers &= ~DISPLAY_LAYER_BG3;
}

/* Shows a credit text (message arg + 0x24e) on the sub screen's BG0: clears
   all of BG0's character tiles, then lays the message out one 32-tile line
   at a time, centred vertically on the screen. A negative arg only clears. */
void Message::DisplayCreditText(int arg) {
    volatile int zero;
    volatile int lineZero;
    int lines;
    int top;
    int idx;
    int charOffset;
    char *chars;
    char *line;

    ResetGlobals();
    gMsgBoxOpen = 0;
    gMsgBoxStyle = 0;
    gMsgDrawingCredits = 1;
    chars = (char *)G2S_GetBG0CharPtr();
    zero = 0;
    MI_CpuFill32(chars, zero, 0x8000); /* the whole sub BG0 character base, 32 KB */
    if (arg < 0)
        return;

    gCurrentMsgId = (arg + MSG_CREDITS);
    idx = gCurrentMsgId;
    gCurrentMsgEntry = (u8 *)((char *)gMessageEntries + idx * 8);
    gMsgTextCursor = gMessageBankBase + MSG_BANK_TEXT_OFFSET + gMessageInfoSection->sectionSize +
                    ((MessageEntry *)((char *)gMessageEntries + idx * 8))->textOffset;
    gMsgLineTiles = MSG_MAP_COLUMNS;
    gMsgOpenAnimStep = 0;
    gMsgLineIndent = 0;
    lines = ((MessageEntry *)((char *)gMessageEntries + idx * 8))->lineCount;
    top = 12 - /* the credit text block is centred on map row 12 */ lines;
    charOffset = (u16)(top << 10);
    gMsgCreditLineTile = (top << 5);
    while (gMsgState != MSG_STATE_WAIT_CLOSE) {
        MeasureLine(0);
        gMsgLineIndent = (MSG_SCREEN_WIDTH - gMsgLineWidth) >> 1;
        line = (char *)G2S_GetBG0CharPtr() + charOffset;
        lineZero = 0;
        MI_CpuFill32(line, lineZero, 0x800); /* one 32-tile line: 0x800 bytes */
        Message::LayoutLine();
        DrawLine(MSG_MAP_COLUMNS);
        charOffset = (u16)(charOffset + 0x800) /* the next line's tiles */;
        gMsgCreditLineTile = gMsgCreditLineTile + MSG_MAP_COLUMNS * 2;
    }
}

/* ResetSubBg0ScreenMap: writes scr[i] = i over the 1024 entries of sub BG0's screen, an
 * identity tile map; daDemo_c's StaffRoll::StartCredit runs it before DisplayCreditText
 */
void Message::ResetSubBg0ScreenMap(void) {
    u16 *scr = (u16 *)G2S_GetBG0ScrPtr();
    int i = 0;
    do {
        scr[i] = i;
        i++;
    } while (i < 1024 /* the entries of a 32x32 screen map */);
}

/* OpenDemoMessage: opens message entry 0 with a fixed window (gMsgBoxWinLeft 0x7f,
 * gMsgBoxWinTop 0x87) and style 1, as OpenMessage does for a given id; called by the
 * daDemo_c script op that places the box in the scene
 */
void Message::OpenDemoMessage(void) {
    volatile int li;
    volatile unsigned short ls;
    int idx;
    int p, s;
    u16* q;
    int i, cnt, rem, div;
    u8* bcPtr;

    gCurrentMsgId = 0;
    ResetGlobals();

    idx = gCurrentMsgId;
    gMsgBoxWinLeft = MSG_BOX_OPEN_FROM_X;
    gMsgBoxWinTop = MSG_BOX_OPEN_FROM_Y;
    gMsgBoxOpen = 0;
    gMsgBoxStyle = 1;
    gCurrentMsgEntry = (u8 *)((char *)gMessageEntries + idx * 8);
    gMsgTextCursor = gMessageBankBase + MSG_BANK_TEXT_OFFSET + gMessageInfoSection->sectionSize +
                    ((MessageEntry *)((char *)gMessageEntries + idx * 8))->textOffset;

    gMsgLineTiles = ((((((MessageEntry *)gCurrentMsgEntry)->width / 8) * 9) + 7) / 8) /* an eighth wider than the text */;
    gMsgOpenAnimStep = 0;
    gMsgLineIndent = 0;

    p = (int)G2_GetBG3CharPtr() + MSG_GLYPH_CHAR_OFFSET;
    li = 0;
    MI_CpuFill32((void *)p, li, MSG_GLYPH_CHAR_SIZE);

    s = (int)G2_GetBG3ScrPtr();
    ls = MSG_BLANK_TILE;
    MI_CpuFill16((void *)s, ls, MSG_SCREEN_SIZE);

    q = (u16 *)G2_GetBG3ScrPtr() + MSG_MAP_POS(1, 1); /* inside the box's border */
    div = gMsgLineTiles;
    cnt = div * ((MessageEntry *)gCurrentMsgEntry)->lineCount * 2;
    for (i = 0; i < cnt; i++) {
        rem = i % div;
        q[rem] = (i + MSG_GLYPH_FIRST_TILE);
        if (div - 1 == rem) {
            q += MSG_MAP_COLUMNS;
        }
        cnt = div * ((MessageEntry *)gCurrentMsgEntry)->lineCount * 2;
    }

    bcPtr = &gMsgState;
    while (*bcPtr < MSG_STATE_FIRST_WAITING) {
        Message::Update();
    }
    SetBg3Offset(-0x11, -0x3c); /* BG3 offset that places the demo box, px */
    gMainScreenLayers |= DISPLAY_LAYER_BG3;
}

static inline int IsKuppaScriptRunning() {
    return gRunningKuppaScript != 0;
}

static inline int IsGameMode(int mode) {
    return gGameMode == mode;
}

/* Opens message msgID. Places the box one of three ways: against the left edge in
   game mode 0 before the intro is done (unless a Kuppa script runs), low on
   the screen in game mode 2, and centred otherwise. Then clears the target
   screen's text tiles and map, lays the box's tiles out row by row from tile
   0x200 (0x2200 on the sub screen), and pumps Message::Update until the
   open state reaches 4. */
void Message::OpenMessage(int msgID) {
    MessageEntry *entry;
    u8 disp2;
    u8 t;
    u16 *map;
    s32 tile;
    u8 divisor;
    s32 i;
    /* Each screen's fill values go through their own stack slots, as the cartridge does. */
    volatile u16 mainBlank;
    volatile u16 subBlank;
    volatile u16 bg3Blank;
    volatile s32 mainZero;
    volatile s32 subZero;
    volatile s32 bg3Zero;

    if (gMessageInfoSection->messageCount <= (u16)msgID)
        return;

    gCurrentMsgId = msgID;
    ResetGlobals();

    gMsgBoxOpen = 1;
    gMsgBoxWinLeft = MSG_BOX_OPEN_FROM_X;
    gMsgBoxWinTop = MSG_BOX_OPEN_FROM_Y;
    if (gCurrentMsgId >= MSG_FIRST_SIGN && gCurrentMsgId < MSG_END_OF_SIGNS) {
        gMsgBoxStyle = 1;
        Sound_PlayBank2_2D(NCS_SE_SYS_KANBAN_OPEN);
    } else {
        gMsgBoxStyle = 0;
        if (!IsGameMode(GAME_MODE_CASTLE_FALL))
            Sound_PlayBank2_2D(NCS_SE_SYS_WIN_OPEN);
    }

    entry = &gMessageEntries[gCurrentMsgId];
    gCurrentMsgEntry = (u8 *)entry;
    {
        s32 ev = entry->textOffset;
        s32 sum = gMessageBankBase + MSG_BANK_TEXT_OFFSET + gMessageInfoSection->sectionSize;
        gMsgTextCursor = sum + ev;
    }
    gMsgLineTiles = (MSG_PX_TO_TILES(entry->width));

    if (IsGameMode(0) && !(gSaveBlock.file.flags2 & FILE_FLAGS2_INTRO_DONE) &&
        !IsKuppaScriptRunning()) {
        gMsgBoxLeft = 0x10; /* left edge of the intro box, px */
        gMsgBoxTop = 0x64; /* top edge of the intro box, px */
        gMsgBoxCenterX = ((((gMsgLineTiles + MSG_BOX_BORDER_TILES) / 2) * 8) + 0xf); /* centre x: left edge plus half the width */
        gMsgBoxCenterY = ((((entry->lineCount * 2 + 1) * 8) / 2) + 0x63); /* centre y: top edge plus half the height */
        gMsgBoxWinLeft = gMsgBoxCenterX;
        gMsgBoxWinTop = gMsgBoxCenterY;
    } else if (IsGameMode(GAME_MODE_CASTLE_FALL)) {
        gMsgBoxLeft = (((MSG_MAP_COLUMNS - (gMsgLineTiles + MSG_BOX_BORDER_TILES)) / 2) * 8);
        gMsgBoxCenterX = MSG_SCREEN_CENTER_X;
        gMsgBoxTop = 0xa0; /* top edge of the box in the castle-fall scene, px */
        gMsgBoxCenterY = ((((entry->lineCount) * 16) / 2) + 0x9f); /* centre y: top edge less one plus half the height */
        gMsgBoxWinLeft = MSG_SCREEN_CENTER_X;
        gMsgBoxWinTop = gMsgBoxCenterY;
    } else {
        gMsgBoxLeft = (((MSG_MAP_COLUMNS - (gMsgLineTiles + MSG_BOX_BORDER_TILES)) / 2) * 8);
        gMsgBoxCenterX = MSG_SCREEN_CENTER_X;
        gMsgBoxCenterY = 0x63; /* centre y of the centred box, px */
        gMsgBoxTop = (0x64 - (((entry->lineCount * 2 + 2) * 8) / 2)); /* its top edge, px */
        gMsgBoxWinLeft = MSG_SCREEN_CENTER_X;
        gMsgBoxWinTop = 0x63; /* the window opens from the box's centre y */
        if (ShouldLowerMusic() != 0)
            Sound::ChangeMusicVolume(MSG_TALK_MUSIC_VOLUME, MSG_MUSIC_DUCK_RATE);
    }

    gMsgOpenAnimStep = 0;
    gMsgLineIndent = 0;
    if (gLoadedFontKind == MSG_FONT_KIND_MAIN_BG1) {
        {
            void *pa = (char *)G2_GetBG1CharPtr() + MSG_GLYPH_CHAR_OFFSET;
            mainZero = 0;
            MI_CpuFill32(pa, mainZero, 0x4000); /* 0x4000 bytes of glyph tiles */
        }
        {
            void *pb = (u16 *)G2_GetBG1ScrPtr() + 0x100; /* map row 8 */
            mainBlank = 0x3ff; /* the blank tile of BG1's palette-0 map */
            MI_CpuFill16(pb, mainBlank, 0x400); /* 0x400 bytes: 512 map entries */
        }
        map = (u16 *)G2_GetBG1ScrPtr() + 0x127; /* row 9, column 7 */
        SetBg1Offset(0, 0);
        tile = MSG_GLYPH_FIRST_TILE;
        gMsgBoxOpen = 0;
    } else if (gLoadedFontKind == MSG_FONT_KIND_SUB_BG1) {
        {
            void *pa = (char *)G2S_GetBG1CharPtr() + MSG_GLYPH_CHAR_OFFSET;
            subZero = 0;
            MI_CpuFill32(pa, subZero, MSG_GLYPH_CHAR_SIZE);
        }
        {
            void *pb = G2S_GetBG1ScrPtr();
            subBlank = 0x22ff; /* the blank tile with palette 2 */
            MI_CpuFill16(pb, subBlank, MSG_SCREEN_SIZE);
        }
        map = (u16 *)G2S_GetBG1ScrPtr() + MSG_MAP_POS(1, 1); /* inside the box's border */
        SetSubBg1Offset(4 - gMsgBoxLeft, 4 - gMsgBoxTop); /* the box's top left, px */
        tile = 0x2200; /* the first glyph tile with palette 2 */
    } else {
        {
            void *pa = (u8 *)G2_GetBG3CharPtr() + MSG_GLYPH_CHAR_OFFSET;
            bg3Zero = 0;
            MI_CpuFill32(pa, bg3Zero, 0x3000); /* 0x3000 bytes of glyph tiles */
        }
        {
            void *pb = G2_GetBG3ScrPtr();
            bg3Blank = 0x37f; /* the blank tile (tile 0x37f) */
            MI_CpuFill16(pb, bg3Blank, MSG_SCREEN_SIZE);
        }
        map = (u16 *)G2_GetBG3ScrPtr() + MSG_MAP_POS(1, 1); /* inside the box's border */
        if (IsGameMode(GAME_MODE_CASTLE_FALL))
            SetBg3Offset(-gMsgBoxLeft, 8 - gMsgBoxTop /* layer offset in px */);
        else
            SetBg3Offset(-gMsgBoxLeft, 4 - gMsgBoxTop /* layer offset in px */);
        tile = MSG_GLYPH_FIRST_TILE;
    }

    divisor = gMsgLineTiles;
    for (i = 0; i < (divisor * ((MessageEntry *)gCurrentMsgEntry)->lineCount * 2); i++) {
        s32 rem = i % divisor;
        map[rem] = tile;
        if (divisor - 1 == rem)
            map += MSG_MAP_COLUMNS;
        tile++;
    }

    while ((t = gMsgState) < MSG_STATE_FIRST_WAITING)
        Message::Update();
    gMsgStateAfterOpen = t;

    disp2 = gLoadedFontKind;
    if (disp2 == MSG_FONT_KIND_MAIN_BG1) {
        gMainScreenLayers |= DISPLAY_LAYER_BG1;
        GX_SetVisiblePlane(gMainScreenLayers);
        return;
    }
    if (disp2 == MSG_FONT_KIND_SUB_BG1) {
        G2S_SetBlendBrightness(gSubScreenLayers | GX_BLEND_PLANEMASK_BD, -7); /* darken the layers by 7/16 */
        G2S_SetWnd0InsidePlane(gSubScreenLayers | GX_WND_PLANEMASK_BG1, 1);
        G2S_SetWndOutsidePlane(GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG2 | GX_WND_PLANEMASK_BG3 |
                                   GX_WND_PLANEMASK_OBJ,
                               0);
        G2S_SetWnd0Position(gMsgBoxWinLeft, gMsgBoxWinTop, gMsgBoxCenterX * 2 - gMsgBoxWinLeft + 1,
                            gMsgBoxCenterY * 2 - gMsgBoxWinTop + 1);
        GXS_SetVisibleWnd(GX_WNDMASK_W0);
        gSubScreenLayers |= DISPLAY_LAYER_BG1;
        GXS_SetVisiblePlane(gSubScreenLayers);
        return;
    }

    if (gCurrentMsgId >= MSG_FIRST_SIGN && gCurrentMsgId < MSG_END_OF_SIGNS) {
        G2_SetBlendBrightness(gMainScreenLayers & ~(GX_WND_PLANEMASK_BG3 | GX_WND_PLANEMASK_OBJ | GX_BLEND_PLANEMASK_BD), 7); /* sign: lighten by 7/16 */
    } else {
        G2_SetBlendBrightness(gMainScreenLayers & ~(GX_WND_PLANEMASK_BG3 | GX_WND_PLANEMASK_OBJ | GX_BLEND_PLANEMASK_BD), -8); /* otherwise: darken by 8/16 */
    }
    G2_SetWnd0InsidePlane(gMainScreenLayers | GX_WND_PLANEMASK_BG3, 1);
    G2_SetWndOutsidePlane(GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 |
                              GX_WND_PLANEMASK_OBJ,
                          0);
    G2_SetWnd0Position(gMsgBoxWinLeft, gMsgBoxWinTop, gMsgBoxCenterX * 2 - gMsgBoxWinLeft + 1,
                       gMsgBoxCenterY * 2 - gMsgBoxWinTop + 1);
    gMsgState = MSG_STATE_IDLE;
    GX_SetVisibleWnd(GX_WNDMASK_W0);
    gMainScreenLayers |= DISPLAY_LAYER_BG3;
    GX_SetVisiblePlane(gMainScreenLayers);
}

/* Whether opening this message lowers the music (OpenMessage) and closing it
   restores it (UpdateWindow). Not while PrepareTalk has already lowered it
   (gMsgDialogueActive, the byte after the shared reset flag at gMsgBoxOpen),
   not in game mode 2, and not for the message ids listed. */
int Message::ShouldLowerMusic(void) {
    short v;
    unsigned int b;
    if (gMsgDialogueActive != 0) goto no;
    b = (gGameMode == GAME_MODE_CASTLE_FALL);
    if (b != 0) goto no;
    v = gCurrentMsgId;
    if (v == 0xcc) goto no; /* this message leaves the music up */
    if (v == 0xce) goto no; /* this message leaves the music up */
    if (v == 0xd0) goto no; /* this message leaves the music up */
    if (v == 0xd3) goto no; /* this message leaves the music up */
    if (v == 0xd4) goto no; /* this message leaves the music up */
    if (v == 0xd5) goto no; /* this message leaves the music up */
    if (v == 0xd6) goto no; /* this message leaves the music up */
    if (v == 0xdb) goto no; /* this message leaves the music up */
    if (v == 0xdc) goto no; /* this message leaves the music up */
    if (v == 0xdd) goto no; /* this message leaves the music up */
    if (v == 0xde) goto no; /* this message leaves the music up */
    if (v == 0xe3) goto no; /* this message leaves the music up */
    if (v == 0xe4) goto no; /* this message leaves the music up */
    if (v == 0xe5) goto no; /* this message leaves the music up */
    if (v == 0xe6) goto no; /* this message leaves the music up */
    return 1;
no:
    return 0;
}

struct Pair { unsigned short v; unsigned short pad; };

extern "C" int ObjectMessageIDToActualMessageID(s16 id) {
    int i;
    extern struct Pair sObjectMessageRanges[];
    extern struct Pair sObjectMessageRangeTargets[];
    for (i = 0x61; i > 0; i--) {
        if (sObjectMessageRanges[i].v > id && sObjectMessageRanges[i - 1].v <= id) {
            return (unsigned short)((id - sObjectMessageRanges[i - 1].v) + sObjectMessageRangeTargets[i - 1].v);
        }
    }
    return id;
}

void Message::OpenObjectMessage(s16 objectMsgID) {
    s16 id = ObjectMessageIDToActualMessageID(objectMsgID);
    OpenMessage(id);
}

void Message::ResetAllGlobals()
{
    ResetGlobals();
    gMsgBoxOpen = 0;
}

enum LoadFont_AssetId { ASSET_D_2D_MARIO_3DFONT_NCL_BIN = 0x0237 };
/* The two EUR font character files in c2d.narc. */
enum LoadFont_ArchivedFile {
    ASSET_D_2D_MARIO_3DFONT_16_16_PAL_NCG_BIN = 0x980d,
    ASSET_D_2D_MARIO_3DFONT_PAL_NCG_BIN = 0x980e,
};

extern "C" void LoadFont(unsigned char arg) {
    void *file;
    void *chars;
    gLoadedFontKind = arg;
    chars = LoadFile(ASSET_D_2D_MARIO_3DFONT_PAL_NCG_BIN);
    if (gLoadedFontKind == 2) {
        LoadFileAt(ASSET_D_2D_MARIO_3DFONT_PAL_NCG_BIN, Mg_GetWorkBuffer());
        gMsgFontWorkBuffer = Mg_GetWorkBuffer();
        file = LoadFile(ASSET_D_2D_MARIO_3DFONT_NCL_BIN);
        /* colours 1.. of the palette; colour 0 stays the backdrop */
        GX_LoadBGPltt((u16 *)file + 1, 2, 0x20);
        Deallocate(file);
    } else if (gLoadedFontKind == 1) {
        MI_CpuCopy32(chars, G2S_GetBG1CharPtr(), 0x4000);
        file = LoadFile(ASSET_D_2D_MARIO_3DFONT_NCL_BIN);
        GXS_LoadBGPltt(file, 0x40, 0x20);
        Deallocate(file);
    } else {
        MI_CpuCopy32(chars, G2_GetBG3CharPtr(), 0x4000);
        file = LoadFile(ASSET_D_2D_MARIO_3DFONT_16_16_PAL_NCG_BIN);
        DecompressLZ16(file, (u8 *)G2_GetBG3CharPtr() + 0x8000);
        Deallocate(file);
    }
    Deallocate(chars);
    gMsgBoxOpen = 0;
    gCurrentMsgId = -1;
}

/* Loads the message bank for the console's language and splits it with
   SetTextGlobals. The VS build's Message::LoadTextVS has the same descending
   language chain, but points at text tables linked into arm9 instead of
   loading a file. */
void Message::LoadText() {
    if (GetOwnerLanguage() == OWNER_LANGUAGE_SPANISH) {
        gMessageBankBase = (int)LoadFile(MESSAGE_BANK_SPN_ASSET);
    } else if (GetOwnerLanguage() == OWNER_LANGUAGE_ITALIAN) {
        gMessageBankBase = (int)LoadFile(MESSAGE_BANK_ITL_ASSET);
    } else if (GetOwnerLanguage() == OWNER_LANGUAGE_GERMAN) {
        gMessageBankBase = (int)LoadFile(MESSAGE_BANK_GMN_ASSET);
    } else if (GetOwnerLanguage() == OWNER_LANGUAGE_FRENCH) {
        gMessageBankBase = (int)LoadFile(MESSAGE_BANK_FRN_ASSET);
    } else {
        gMessageBankBase = (int)LoadFile(MESSAGE_BANK_ENG_ASSET);
    }
    SetTextGlobals();
}
