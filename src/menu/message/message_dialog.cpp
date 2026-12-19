#pragma defer_codegen off
#include "base_types.h"
#include "nitro/hw/io_registers.h"
#include "menu/message/message_screen.h"
#include "game/game_mode.h"
#include "menu/message/message_text_bank.h"
#include "game/player/player_controls.h"
#include "engine/input/controller_state.h"
#include "engine/save/save_file.h"
#include "nitro/pad/pad_key_masks.h"
#include "audio/sound_player.h"

extern "C" {
extern u8 gSubScreenLayers;
extern u8 gMainScreenLayers;
extern u8 gMsgBoxWinTop;
extern u8 gMsgBoxLeft;
extern u8 gMsgBoxWinLeft;
extern u8 gMsgLineIndent;
extern u8 gMsgBoxOpen;
extern u8 gMsgDialogueActive;
extern u8 gMsgDrawOnSubBg0;
extern u8 gMsgScriptCloseRequest;
extern u8 gMsgClosing;
extern u8 gMsgBg2NextTile;
extern u8 gMsgPenXInTile;
extern u8 gMsgOpenAnimStep;
extern u8 gMsgChoiceResult;

extern u8 gMsgChoiceLine;

extern u8 gMsgChoiceIndex;
extern u8 gMsgDrawingCredits;
extern u8 gMsgChoiceMode;
extern u8 gLoadedFontKind;
extern u8 gMsgPageScrolls;
extern u8 gMsgScrollStep;
extern u8 gMsgCharCount;
extern u8 gMsgLineTiles;
extern u8 gMsgStateAfterOpen;
extern u8 gMsgLineWidth;
extern u8 gMsgLineIndex;
extern u8 gMsgAppendToLine;
extern u8 gMsgState;
extern u8 gMsgDrawnLines;
extern u8 gMsgBoxStyle;
extern u8 gMsgBoxCenterY;
extern u8 gMsgBoxTop;
extern u8 gMsgBoxCenterX;
extern s16 gMsgChoiceTouchAnchorY;
extern s16 gMsgChoiceTouchDragY;
extern u16 gMsgCreditLineTile;

extern u8 gMsgChoicePositions[];
extern u8 *gCurrentMsgEntry;
extern u8 *gMsgTextCursor;
extern void *gMsgFontWorkBuffer;
extern int gMsgTextCodeIndex;
extern int gMsgGlyphCount;
extern u8 gMsgCharWidths[];
extern int gMsgGlyphBuffer[];
extern s32 gFrameStep;
u16 sDecimalPlaceValues[4] = {100, 10, 1, 0};
u8 sStarGlyphPairs[8] = {242, 244, 246, 248, 250, 252, 254, 0};

void (*MSG_GEN_TEXT_FUNCS[3])(void) = {
    (void (*)(void))&Message::AddNumber,
    (void (*)(void))&Message::AddChoice,
    (void (*)(void))&Message::AddCharPair,
};
u8 sDigitGlyphs[12] __attribute__((aligned(4))) = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0, 0};

int sGlyphRowLowMasks[8] = {
    0x00000000, 0x0000000f, 0x000000ff, 0x00000fff, 0x0000ffff, 0x000fffff, 0x00ffffff, 0x0fffffff,
};
int sGlyphRowHighMasks[8] = {
    0xffffffff, 0xfffffff0, 0xffffff00, 0xfffff000, 0xffff0000, 0xfff00000, 0xff000000, 0xf0000000,
};
int sTextColorMasks[8] = {
    0xffffffff, 0xdddddddd, 0xbbbbbbbb, 0x99999999, 0x77777777, 0x55555555, 0x33333333, 0x11111111,
};
extern u8 sSmallFontGlyphWidths[];
extern u8 sLargeFontGlyphWidths[];
extern u32 gNextActorUpdateMask;
extern u8 gGameMode;
extern ControllerInput gControllerInputs[];
extern u16 gPadDataPressed[];
extern s32 gGlobalTimer;
extern struct OamAttr gMessageWaitMarkerTinted;
extern struct OamAttr gMessageWaitMarker;
extern struct OamAttr gMessageChoiceCursor;
extern struct OamAttr gMessageChoiceCursorBlink;
extern int IsButtonInputValid(void);
}
extern u8 NumStars(void);
extern int NumRabbitsCaught(void);

struct OamAttr;
#include "engine/render/sprite_oam.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/mi/mi_memory_ops.h"
#include "nitro/gx/gx_2d.h"
#include "nitro/gx/gx_display.h"
#include "audio/sound_ids.h"

static inline int IsCastleFallCutsceneRunning(void) {
    return gGameMode == GAME_MODE_CASTLE_FALL;
}

void Message::EndTalk() {
    Sound::ChangeMusicVolume(SOUND_VOLUME_MAX, MSG_MUSIC_RESTORE_RATE);
    gMsgDialogueActive = 0;
}

void Message::PrepareTalk() {
    Sound::ChangeMusicVolume(MSG_TALK_MUSIC_VOLUME, MSG_MUSIC_DUCK_RATE);
    gMsgDialogueActive = 1;
}

void Message::AddChoice() {
    struct S {
        u8 b[8];
    };
    struct S *p = (struct S *)gMsgTextCursor;
    u16 v = p->b[4] | (p->b[3] << 8);
    u8 idx;
    switch (v) {
    case 0:
        gMsgChoiceLine = gMsgLineIndex;
        break;
    case 1:
        idx = gMsgChoiceIndex;
        gMsgChoiceIndex = idx + 1;
        gMsgChoicePositions[idx] = gMsgLineWidth;
        AddChar(MSG_CHAR_SPACER);
        gMsgChoiceMode = MSG_CHOICE_MODE_ROW;
        break;
    case MSG_CHOICE_MODE_3:
        idx = gMsgChoiceIndex;
        gMsgChoiceIndex = idx + 1;
        gMsgChoicePositions[idx] = gMsgLineIndex;
        AddChar(MSG_CHAR_SPACER);
        gMsgChoiceMode = MSG_CHOICE_MODE_3;
        break;
    case MSG_CHOICE_MODE_COLUMN:
        idx = gMsgChoiceIndex;
        gMsgChoiceIndex = idx + 1;
        gMsgChoicePositions[idx] = gMsgLineIndex;
        AddChar(MSG_CHAR_SPACER);
        gMsgChoiceMode = MSG_CHOICE_MODE_COLUMN;
        break;
    }
}

void Message::AddNumber(void) {
    struct MsgTextChar {
        u8 escape;
        u8 length;
        u8 command;
        u8 indexHi;
        u8 indexLo;
        u8 mode;
        u8 base;
    };

    struct MsgTextChar *state = (struct MsgTextChar *)gMsgTextCursor;
    u16 idx = state->indexLo | (state->indexHi << 8);
    switch (idx) {
    case 0: {
        u8 mode = state->mode;
        u8 num = 0;
        int leading = 0;
        u8 base = state->base;
        int i;
        switch (mode) {
        case MSG_NUMBER_STARS_LEFT:
            num = base - NumStars();
            break;
        case MSG_NUMBER_RABBITS_CAUGHT:
            num = NumRabbitsCaught();
            break;
        case MSG_NUMBER_GLOWING_RABBITS_LEFT:
            num = base - SaveData::NumGlowingRabbitsFound();
            break;
        }
        for (i = 0; i < MSG_NUMBER_DIGITS; i++) {
            int q = num / sDecimalPlaceValues[i];
            if (q != 0 || leading != 0 || i == MSG_NUMBER_DIGITS - 1) {
                Message::AddChar(sDigitGlyphs[q]);
                leading = 1;
            }
            num = num % sDecimalPlaceValues[i];
        }
        break;
    }
    case 1:
        break;
    }
}

void Message::AddCharPair() {
    struct MsgTextChar {
        u8 escape;
        u8 length;
        u8 command;
        u8 indexHi;
        u8 indexLo;
    };
    struct MsgTextChar *state = (struct MsgTextChar *)gMsgTextCursor;
    u16 idx = state->indexLo | (state->indexHi << 8);
    AddChar(sStarGlyphPairs[idx]);
    AddChar((u8)(sStarGlyphPairs[idx] + 1));
}

void Message::ScrollText(void) {
    int n;
    int i;
    int j;
    u32 *p;

    if (gLoadedFontKind != MSG_FONT_KIND_MAIN_BG3) {
        p = (u32 *)((u32)G2S_GetBG1CharPtr() + MSG_GLYPH_CHAR_OFFSET);
    } else {
        p = (u32 *)((int)G2_GetBG3CharPtr() + MSG_GLYPH_CHAR_OFFSET);
    }

    for (i = 0; i < ((MessageEntry *)gCurrentMsgEntry)->lineCount * 2; i++) {
        for (j = 0; j < gMsgLineTiles; j++) {
            MI_CpuCopy32(p + MSG_SCROLL_ROWS, p, MSG_SCROLL_ROWS * sizeof(u32));
            if (i == ((MessageEntry *)gCurrentMsgEntry)->lineCount * 2 - 1) {
                p[MSG_SCROLL_ROWS + 0] = 0;
                p[MSG_SCROLL_ROWS + 1] = 0;
                p[MSG_SCROLL_ROWS + 2] = 0;
                p[MSG_SCROLL_ROWS + 3] = 0;
            } else {
                MI_CpuCopy32(p + gMsgLineTiles * MSG_TILE_WORDS, p + MSG_SCROLL_ROWS, MSG_SCROLL_ROWS * sizeof(u32));
            }
            p += MSG_TILE_WORDS;
        }
    }

    n = ((MessageEntry *)gCurrentMsgEntry)->lineCount * 2;
    if (gLoadedFontKind != MSG_FONT_KIND_MAIN_BG3) {
        p = (u32 *)((u32)G2S_GetBG1CharPtr() + ((gMsgLineTiles * (n - 1) + MSG_GLYPH_FIRST_TILE) << 5) + MSG_SCROLL_ROWS * sizeof(u32));
    } else {
        p = (u32 *)((int)G2_GetBG3CharPtr() + ((gMsgLineTiles * (n - 1) + MSG_GLYPH_FIRST_TILE) << 5) + MSG_SCROLL_ROWS * sizeof(u32));
    }

    {
        int cnt = gMsgCharCount;
        int k;
        u8 pos = gMsgLineIndent;

        k = 0;
        if (cnt > 0) {
            int base = gMsgScrollStep;
            u8 *widths = gMsgCharWidths;

            do {
                u8 bit = pos & MSG_TILE_PX_MASK;
                int word = (u32)pos >> 3;
                u32 *q = &p[word << 3];
                int *mask = &sGlyphRowHighMasks[bit];

                p[word << 3] |= *mask & ((u32 *)gMsgGlyphBuffer)[base];
                q[1] |= *mask & ((u32 *)gMsgGlyphBuffer)[base + 1];
                q[2] |= *mask & ((u32 *)gMsgGlyphBuffer)[base + 2];
                q[3] |= *mask & ((u32 *)gMsgGlyphBuffer)[base + 3];

                if (bit != 0) {
                    int *omask = &sGlyphRowLowMasks[bit];

                    q[8] = ((u32 *)gMsgGlyphBuffer)[base] & *omask;
                    q[9] = ((u32 *)gMsgGlyphBuffer)[base + 1] & *omask;
                    q[10] = ((u32 *)gMsgGlyphBuffer)[base + 2] & *omask;
                    q[11] = ((u32 *)gMsgGlyphBuffer)[base + 3] & *omask;
                }

                pos = (u8)(pos + *widths);
                base += MSG_GLYPH_HEIGHT;
                widths++;
                k++;
            } while (k < cnt);
        }
    }

    gMsgScrollStep += MSG_SCROLL_ROWS - 1;
}

void Message::DrawGlyphRun(int mode) {
    int base;
    int opcode;
    unsigned int acc;
    int size;
    int startRow;
    int r4addr;
    unsigned char *cursor;
    acc = gMsgLineIndent;
    base = (int)G2_GetBG3CharPtr() + MSG_LARGE_FONT_CHAR_OFFSET;
    startRow = 0;
    size = MSG_TILE_PAIR_BYTES;
    for (;;) {
        cursor = gMsgTextCursor;
        opcode = *cursor;
        switch (opcode) {
        case MSG_CODE_LINE_END:
            return;
        case MSG_CODE_ESCAPE:
            gMsgTextCursor = cursor + cursor[1];
            continue;
        case MSG_CODE_END:
            return;
        }
        if (mode != 0) {
            r4addr = (int)G2_GetBG2CharPtr() + (((gMsgBg2NextTile + MSG_GLYPH_SECOND_BLOCK_TILE) + (acc >> 3)) << 5);
        } else {
            r4addr = (u32)G2S_GetBG0CharPtr() + (((gMsgLineTiles + MSG_GLYPH_FIRST_TILE) + (acc >> 3)) << 5);
        }
        if ((acc & MSG_LARGE_FONT_COL_MASK) == 0) {
            int lo2 = opcode & MSG_LARGE_FONT_COL_MASK;
            int hi2 = opcode & MSG_LARGE_FONT_ROW_MASK;
            int w;
            MI_CpuCopy32((void *)(base + (((lo2 << 1) + (hi2 << 2)) << 5)), (void *)r4addr, size);
            w = MSG_PX_TO_TILES(gMsgLineWidth);
            MI_CpuCopy32((void *)(base + ((lo2 + ((hi2 << 1) + MSG_FONT_SHEET_COLUMNS / 2)) << 6)),
                         (void *)(r4addr + (w << 5)), size);
        } else {
            int lo;
            int hi;
            int r8addr;
            int sh;
            int r7addr;
            int i;
            int row;
            short rem;
            short val;
            int w8;
            int inv;
            int lshift;
            int rshift;
            lo = opcode & MSG_LARGE_FONT_COL_MASK;
            hi = opcode & MSG_LARGE_FONT_ROW_MASK;
            r8addr = base + (((lo << 1) + (hi << 2)) << 5);
            sh = acc & MSG_TILE_PX_MASK;
            val = (short)(int)sLargeFontGlyphWidths[opcode];
            row = startRow;
            w8 = (MSG_PX_TO_TILES(gMsgLineWidth)) << 3;
            r7addr = r8addr + MSG_TILE_BYTES;
            lshift = sh << 2;
            inv = MSG_TILE_PX - sh;
            rshift = inv << 2;
            for (; row < MSG_GLYPH_HEIGHT; row++) {
                i = (row >> 3) * w8 + (row & MSG_TILE_PX_MASK);
                ((int *)r4addr)[i] |= *(int *)r8addr << lshift;
                rem = val;
                rem -= inv;
                if (rem > 0) {
                    (((int *)r4addr) + i)[MSG_TILE_WORDS] =
                        (*(unsigned int *)r8addr >> rshift) | (*(int *)r7addr << lshift);
                    rem = rem - MSG_TILE_PX;
                }
                if (rem > 0)
                    *(int *)((char *)r4addr + (i << 2) + MSG_TILE_PAIR_BYTES) = *(unsigned int *)r7addr >> rshift;
                r8addr += sizeof(int);
                r7addr += sizeof(int);
                if (row == MSG_TILE_PX_MASK) {
                    r8addr += MSG_FONT_SHEET_COLUMNS * MSG_TILE_BYTES - MSG_TILE_BYTES;
                    r7addr += MSG_FONT_SHEET_COLUMNS * MSG_TILE_BYTES - MSG_TILE_BYTES;
                }
            }
        }
        acc = (u8)(acc + sLargeFontGlyphWidths[opcode]);
        gMsgTextCursor = gMsgTextCursor + 1;
    }
}

#pragma push

#pragma opt_common_subs off
void Message::DrawLine(int a0) {
    int start;
    int *sl;
    int j;
    u32 sb;
    int i;
    int off;
    u8 n;
    int step;

    if (gMsgDrawOnSubBg0 != 0) {
        sl = (int *)((u32)G2S_GetBG0CharPtr() + ((gMsgDrawnLines * gMsgLineTiles * 2 + MSG_GLYPH_FIRST_TILE) << 5));
    } else if (gMsgDrawingCredits != 0) {
        sl = (int *)((u32)G2S_GetBG0CharPtr() + (gMsgCreditLineTile << 5));
    } else if (gLoadedFontKind == MSG_FONT_KIND_MAIN_BG1) {
        sl = (int *)(((char *)G2_GetBG1CharPtr()) +
                     ((gMsgDrawnLines * gMsgLineTiles * 2 + MSG_GLYPH_FIRST_TILE) << 5));
    } else if (gLoadedFontKind == MSG_FONT_KIND_SUB_BG1) {
        sl = (int *)(((char *)G2S_GetBG1CharPtr()) +
                     ((gMsgDrawnLines * gMsgLineTiles * 2 + MSG_GLYPH_FIRST_TILE) << 5));
    } else {
        sl = (int *)(((char *)G2_GetBG3CharPtr()) +
                     ((gMsgDrawnLines * gMsgLineTiles * 2 + MSG_GLYPH_FIRST_TILE) << 5));
    }

    start = gMsgLineIndent;
    n = gMsgCharCount;
    step = (a0 - 1) << 5;

    sb = (u32)(((long long)(int)start));
    for (j = 0; j < MSG_GLYPH_HEIGHT; j++) {
        for (i = 0; i < n; i++) {
            int blk = sb >> 3;
            u8 col = sb & MSG_TILE_PX_MASK;
            int row = blk * 8;
            sl[row] = sl[row] | (sGlyphRowHighMasks[col] & gMsgGlyphBuffer[j + i * MSG_GLYPH_HEIGHT]);
            if (col != 0) {
                (sl + row)[MSG_TILE_WORDS] = sGlyphRowLowMasks[col] & gMsgGlyphBuffer[j + i * MSG_GLYPH_HEIGHT];
            }
            sb = (u8)(sb + gMsgCharWidths[i]);
        }
        sl++;
        if (j == MSG_TILE_PX_MASK) {
            sl = (int *)(((char *)sl) + step);
        }
        sb = start;
    }

    gMsgDrawnLines = gMsgDrawnLines + 1;
}
#pragma pop

void Message::AddChar(u8 c) {
    int i;
    int *ip;
    unsigned int word;
    unsigned int masked;
    int mask;
    int sh;

    if (gLoadedFontKind == MSG_FONT_KIND_MAIN_BG1)
        ip = (int *)((char *)gMsgFontWorkBuffer + (((c & MSG_FONT_COL_MASK) + ((c & MSG_FONT_ROW_MASK) << 1)) << 5));
    else if (gLoadedFontKind == MSG_FONT_KIND_SUB_BG1)
        ip = (int *)((char *)G2S_GetBG1CharPtr() + (((c & MSG_FONT_COL_MASK) + ((c & MSG_FONT_ROW_MASK) << 1)) << 5));
    else
        ip = (int *)((char *)G2_GetBG3CharPtr() + (((c & MSG_FONT_COL_MASK) + ((c & MSG_FONT_ROW_MASK) << 1)) << 5));

    mask = sTextColorMasks[gMsgBoxStyle];
    sh = gMsgPenXInTile;
    for (i = 0; i < MSG_GLYPH_HEIGHT; i++) {
        word = *ip++;
        masked = word & mask;
        if (sh != 0) {
            masked = (masked >> ((MSG_TILE_PX - sh) << 2)) | (masked << (sh << 2));
            gMsgGlyphBuffer[gMsgGlyphCount] = masked;
        } else {
            gMsgGlyphBuffer[gMsgGlyphCount] = masked;
        }
        if (i == MSG_TILE_PX_MASK)
            ip += MSG_FONT_SHEET_COLUMNS * MSG_TILE_WORDS - MSG_TILE_WORDS;
        gMsgGlyphCount = gMsgGlyphCount + 1;
    }

    {
        unsigned char width = sSmallFontGlyphWidths[c];
        int b = gMsgLineWidth;
        int d = gMsgPenXInTile;
        gMsgPenXInTile = (d + width) & MSG_TILE_PX_MASK;
        gMsgCharWidths[gMsgCharCount] = width;
        gMsgLineWidth = b + width;
        gMsgCharCount = gMsgCharCount + 1;
    }
}

void Message::MeasureLine(int mode) {
    int i;
    u8 *p = gMsgTextCursor;
    gMsgCharCount = 0;
    gMsgLineWidth = 0;
    i = 0;
    for (;;) {
        u8 v = p[i];
        i++;
        switch (v) {
        case MSG_CODE_END:
            gMsgState = MSG_STATE_WAIT_CLOSE;
            return;
        case MSG_CODE_LINE_END:
            gMsgState = MSG_STATE_DRAW_LINE;
            return;
        case MSG_CODE_ESCAPE:
            break;
        default:
            if (mode == 0)
                gMsgLineWidth = gMsgLineWidth + sSmallFontGlyphWidths[v];
            else
                gMsgLineWidth = gMsgLineWidth + sLargeFontGlyphWidths[v];
            gMsgCharCount = gMsgCharCount + 1;
            break;
        }
    }
}

void Message::LayoutLine() {
    int added = 0;

    gMsgPenXInTile = gMsgLineIndent & MSG_TILE_PX_MASK;
    if (gMsgAppendToLine == 0) {
        volatile int fill = 0;
        gMsgGlyphCount = 0;
        gMsgCharCount = 0;
        gMsgLineWidth = 0;
        MI_CpuFill32(gMsgGlyphBuffer, fill, MSG_GLYPH_BUFFER_BYTES);
    }

    while (1) {
        u8 *cur;
        u8 c;
        cur = gMsgTextCursor;
        c = *cur;
        switch (c) {
        case MSG_CODE_END:
            if (added != 0) {
                if (gMsgPageScrolls == 0) {
                    gMsgState = MSG_STATE_DRAW_LINE;
                } else {
                    gMsgState = MSG_STATE_SCROLL;
                    gMsgScrollStep = 0;
                }
                gMsgLineIndex = gMsgLineIndex + 1;
            } else {
                if (gMsgPageScrolls != 0) {
                    u8 *p = gCurrentMsgEntry;
                    u8 v = gMsgLineIndex;
                    if (v < ((MessageEntry *)p)->lineCount) {
                        gMsgLineIndex = v + 1;
                        gMsgScrollStep = 0;
                        gMsgState = MSG_STATE_SCROLL;
                    } else {
                        u8 m = gMsgChoiceMode;
                        if (m == MSG_CHOICE_MODE_ROW) {
                            gMsgState = MSG_STATE_CHOICE_ROW;
                            gMsgChoiceIndex = 0;
                        } else if (m == MSG_CHOICE_MODE_3) {
                            gMsgState = MSG_STATE_CHOICE_3;
                            gMsgChoiceIndex = 0;
                        } else if (m == MSG_CHOICE_MODE_COLUMN) {
                            gMsgState = MSG_STATE_CHOICE_COLUMN;
                            gMsgChoiceIndex = 0;
                        } else {
                            gMsgState = MSG_STATE_WAIT_CLOSE;
                        }
                    }
                } else {
                    u8 m = gMsgChoiceMode;
                    if (m == MSG_CHOICE_MODE_ROW) {
                        gMsgState = MSG_STATE_CHOICE_ROW;
                        gMsgChoiceIndex = 0;
                    } else if (m == MSG_CHOICE_MODE_3) {
                        gMsgState = MSG_STATE_CHOICE_3;
                        gMsgChoiceIndex = 0;
                    } else if (m == MSG_CHOICE_MODE_COLUMN) {
                        gMsgState = MSG_STATE_CHOICE_COLUMN;
                        gMsgChoiceIndex = 0;
                    } else {
                        gMsgState = MSG_STATE_WAIT_CLOSE;
                    }
                }
            }
            return;

        case MSG_CODE_ESCAPE: {
            u8 idx = cur[2];
            gMsgTextCodeIndex = idx;
            (MSG_GEN_TEXT_FUNCS + idx)[-1]();
            gMsgTextCursor = gMsgTextCursor + gMsgTextCursor[1];
            continue;
        }

        case MSG_CODE_LINE_END:
            if (gMsgPageScrolls != 0) {
                u8 *p = gCurrentMsgEntry;
                u8 v = gMsgLineIndex;
                if (v != ((MessageEntry *)p)->lineCount) {
                    gMsgLineIndex = v + 1;
                    gMsgState = MSG_STATE_SCROLL;
                    gMsgScrollStep = 0;
                    if (gMsgLineIndex != ((MessageEntry *)p)->lineCount) {
                        gMsgTextCursor = cur + 1;
                    }
                    return;
                }
                gMsgState = MSG_STATE_WAIT_PAGE;
                return;
            } else {
                u8 *p = gCurrentMsgEntry;
                u8 v = gMsgLineIndex;
                if (v != ((MessageEntry *)p)->lineCount) {
                    gMsgLineIndex = v + 1;
                    if (gMsgLineIndex != ((MessageEntry *)p)->lineCount) {
                        gMsgTextCursor = cur + 1;
                    }
                    gMsgState = MSG_STATE_DRAW_LINE;
                    return;
                }
                gMsgState = MSG_STATE_WAIT_PAGE;
                return;
            }

        default:
            AddChar(c);
            added = 1;
            gMsgTextCursor = gMsgTextCursor + 1;
        }
    }
}

int Message::UpdateWindow() {
    if (gMsgClosing == 0) {
        if (gMsgBoxWinLeft > gMsgBoxLeft || gMsgBoxWinTop > gMsgBoxTop) {
            int t;
            s16 v;
            int mask;

            gMsgOpenAnimStep++;
            t = gMsgOpenAnimStep * (gMsgBoxCenterX - gMsgBoxLeft + 1);
            t = gMsgBoxCenterX - t / 8;
            v = t;
            if (v < 0)
                gMsgBoxWinLeft = 0;
            else
                gMsgBoxWinLeft = t;
            t = gMsgOpenAnimStep * (gMsgBoxCenterY - gMsgBoxTop + 1);
            gMsgBoxWinTop = gMsgBoxCenterY - t / 8;
            mask = 0;
            if (gMsgBoxWinLeft <= gMsgBoxLeft) {
                gMsgBoxWinLeft = gMsgBoxLeft;
                mask = MSG_OPEN_LEFT_ARRIVED;
            }
            if (gMsgBoxWinTop <= gMsgBoxTop) {
                mask |= MSG_OPEN_TOP_ARRIVED;
                gMsgBoxWinTop = gMsgBoxTop;
            }
            if (mask == (MSG_OPEN_LEFT_ARRIVED | MSG_OPEN_TOP_ARRIVED))
                gMsgState = gMsgStateAfterOpen;

            if (gLoadedFontKind != MSG_FONT_KIND_MAIN_BG3) {
                G2S_SetWnd0Position(gMsgBoxWinLeft, gMsgBoxWinTop,
                                    gMsgBoxCenterX * 2 - gMsgBoxWinLeft + 1,
                                    gMsgBoxCenterY * 2 - gMsgBoxWinTop + 1);
            } else {
                G2_SetWnd0Position(gMsgBoxWinLeft, gMsgBoxWinTop,
                                   gMsgBoxCenterX * 2 - gMsgBoxWinLeft + 1,
                                   gMsgBoxCenterY * 2 - gMsgBoxWinTop + 1);
            }
            return 0;
        }
        return 1;
    }

    if (gMsgBoxWinLeft < gMsgBoxCenterX && gMsgBoxWinTop < gMsgBoxCenterY) {
        int t;
        int t2;

        gMsgOpenAnimStep--;
        t = gMsgOpenAnimStep * (gMsgBoxCenterX - gMsgBoxLeft + 1);
        t2 = gMsgOpenAnimStep * (gMsgBoxCenterY - gMsgBoxTop + 1);
        gMsgBoxWinLeft = gMsgBoxCenterX - t / 8;
        gMsgBoxWinTop = gMsgBoxCenterY - t2 / 8;
        gMsgBoxWinLeft += MSG_BOX_CLOSE_STEP_X;
        gMsgBoxWinTop += MSG_BOX_CLOSE_STEP_Y;
        if (gMsgBoxWinLeft >= gMsgBoxCenterX)
            gMsgBoxWinLeft = gMsgBoxCenterX;
        if (gMsgBoxWinTop >= gMsgBoxCenterY)
            gMsgBoxWinTop = gMsgBoxCenterY;

        if (gLoadedFontKind != MSG_FONT_KIND_MAIN_BG3) {
            G2S_SetWnd0Position(gMsgBoxWinLeft, gMsgBoxWinTop,
                                gMsgBoxCenterX * 2 - gMsgBoxWinLeft + 1,
                                gMsgBoxCenterY * 2 - gMsgBoxWinTop + 1);
        } else {
            G2_SetWnd0Position(gMsgBoxWinLeft, gMsgBoxWinTop,
                               gMsgBoxCenterX * 2 - gMsgBoxWinLeft + 1,
                               gMsgBoxCenterY * 2 - gMsgBoxWinTop + 1);
        }
        return 0;
    }

    gNextActorUpdateMask &= ~0x80000000u;
    if (ShouldLowerMusic() != 0) {
        Sound::ChangeMusicVolume(SOUND_VOLUME_MAX, MSG_MUSIC_RESTORE_RATE);
    }
    gMsgBoxOpen = 0;
    gMsgClosing = 0;
    if (gLoadedFontKind != MSG_FONT_KIND_MAIN_BG3) {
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

void Message::Update() {
    switch (gMsgState) {
    case MSG_STATE_LAYOUT: {
        if (!IsCastleFallCutsceneRunning()) {
            gMsgLineIndent = 0;
        } else {
            MeasureLine(0);
            gMsgLineIndent = (u8)((((MessageEntry *)gCurrentMsgEntry)->width - gMsgLineWidth) >> 1);
        }
        LayoutLine();
        return;
    }
    case MSG_STATE_DRAW_LINE: {
        DrawLine(gMsgLineTiles);
        gMsgState = MSG_STATE_LAYOUT;
        return;
    }
    case MSG_STATE_SCROLL: {
        gMsgLineIndent = 0;
        ScrollText();
        gMsgScrollStep += 1;
        if (gMsgScrollStep != MSG_GLYPH_HEIGHT) {
            return;
        }
        gMsgState = MSG_STATE_LAYOUT;
        gMsgLineIndent = 0;
        LayoutLine();
        return;
    }
    case MSG_STATE_CHOICE_ROW: {
        s16 t;
        if (IsButtonInputValid() != 0) {
            gMsgChoiceResult = gMsgChoiceIndex + 1;
            gMsgClosing = 1;
            return;
        }
        t = gControllerInputs[gActivePlayerSlot].nx;
        if (t > MSG_STICK_THRESHOLD) {
            if (gMsgChoiceIndex == 0) {
                Sound_PlayBank2_2D(NCS_SE_SYS_MENU_CURSOR);
            }
            gMsgChoiceIndex = 1;
        } else if (t < -MSG_STICK_THRESHOLD) {
            if (gMsgChoiceIndex != 0) {
                Sound_PlayBank2_2D(NCS_SE_SYS_MENU_CURSOR);
            }
            gMsgChoiceIndex = 0;
        } else if (gSaveBlock.file.controllerMode == 0 &&
                   (*(u16 *)((u8 *)gPadDataPressed + gActivePlayerSlot * 4) & (PAD_KEY_RIGHT | PAD_KEY_LEFT))) {
            gMsgChoiceIndex ^= 1;
            Sound_PlayBank2_2D(NCS_SE_SYS_MENU_CURSOR);
        }
        {
            int r5 = gMsgChoicePositions[gMsgChoiceIndex] + gMsgBoxLeft + MSG_CURSOR_OFFSET_X;
            int r4 = gMsgBoxTop + (gMsgChoiceLine * MSG_CHOICE_LINE_PX) + MSG_CURSOR_OFFSET_Y;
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
            gMsgChoiceResult = gMsgChoiceIndex + 1;
            gMsgClosing = 1;
            return;
        }
        t = gControllerInputs[gActivePlayerSlot].ny;
        if (t > MSG_STICK_THRESHOLD) {
            if (gMsgChoiceIndex == 0) {
                Sound_PlayBank2_2D(NCS_SE_SYS_MENU_CURSOR);
            }
            gMsgChoiceIndex = 1;
        } else if (t < -MSG_STICK_THRESHOLD) {
            if (gMsgChoiceIndex != 0) {
                Sound_PlayBank2_2D(NCS_SE_SYS_MENU_CURSOR);
            }
            gMsgChoiceIndex = 0;
        } else if (gSaveBlock.file.controllerMode == 0 &&
                   (*(u16 *)((u8 *)gPadDataPressed + gActivePlayerSlot * 4) & (PAD_KEY_UP | PAD_KEY_DOWN))) {
            gMsgChoiceIndex ^= 1;
            Sound_PlayBank2_2D(NCS_SE_SYS_MENU_CURSOR);
        }
        {
            int r5 = gMsgBoxLeft + MSG_CURSOR_OFFSET_X;
            int r4 = gMsgBoxTop + (gMsgChoicePositions[gMsgChoiceIndex] * MSG_CHOICE_LINE_PX) + MSG_CURSOR_OFFSET_Y;
            if (gGlobalTimer & (MSG_CURSOR_BLINK_FRAMES / gFrameStep)) {
                OAM::Render(0, &gMessageChoiceCursorBlink, r5, r4, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
            } else {
                OAM::Render(0, &gMessageChoiceCursor, r5, r4, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
            }
            return;
        }
    }
    case MSG_STATE_CHOICE_3: {
        int touchBegan;
        int idx;
        u8 f0;
        if (IsButtonInputValid() != 0) {
            gMsgChoiceResult = gMsgChoiceIndex + 1;
            gMsgClosing = 1;
            return;
        }
        idx = gActivePlayerSlot;

        touchBegan = 0;
        f0 = gTouchInfo[idx].held;
        if (f0 != 0 && gTouchInfo[idx].edge != 0)
            touchBegan = 1;
        if (touchBegan != 0) {
            gMsgChoiceTouchAnchorY = gTouchInfo[idx].y;
            gMsgChoiceTouchAnchorY -= (s16)(gMsgChoiceIndex * MSG_TOUCH_STEP_PX);
        } else if (f0 != 0) {
            s16 debval = gTouchInfo[idx].y;
            gMsgChoiceTouchDragY = debval - gMsgChoiceTouchAnchorY;
            if (gMsgChoiceTouchDragY > MSG_TOUCH_DRAG_MAX) {
                gMsgChoiceTouchDragY = MSG_TOUCH_DRAG_MAX;
                gMsgChoiceTouchAnchorY = debval - MSG_TOUCH_DRAG_MAX;
            } else if (gMsgChoiceTouchDragY < 0) {
                gMsgChoiceTouchDragY = 0;
                gMsgChoiceTouchAnchorY = debval;
            }
            switch (gMsgChoiceIndex) {
            case 0:
                if (gMsgChoiceTouchDragY > 0 && gMsgChoiceTouchDragY >= MSG_TOUCH_STEP_PX) {
                    gMsgChoiceIndex += 1;
                    Sound_PlayBank2_2D(NCS_SE_SYS_MENU_CURSOR);
                }
                break;
            case 1:
                if (gMsgChoiceTouchDragY > 0) {
                    if (gMsgChoiceTouchDragY >= MSG_TOUCH_DRAG_MAX) {
                        gMsgChoiceIndex += 1;
                        Sound_PlayBank2_2D(NCS_SE_SYS_MENU_CURSOR);
                    } else if (gMsgChoiceTouchDragY <= 6) {
                        gMsgChoiceIndex -= 1;
                        Sound_PlayBank2_2D(NCS_SE_SYS_MENU_CURSOR);
                    }
                }
                break;
            case 2:
                if (gMsgChoiceTouchDragY > 0 && gMsgChoiceTouchDragY <= 14) {
                    gMsgChoiceIndex -= 1;
                    Sound_PlayBank2_2D(NCS_SE_SYS_MENU_CURSOR);
                }
                break;
            }
        } else if (gSaveBlock.file.controllerMode == 0) {
            u16 mask = gPadDataPressed[idx * 2];
            if (mask & (PAD_KEY_UP | PAD_KEY_DOWN)) {
                u8 target = (mask & PAD_KEY_UP) ? 0 : 2;
                if (gMsgChoiceIndex != target) {
                    if (target != 0) {
                        gMsgChoiceIndex += 1;
                    } else {
                        gMsgChoiceIndex -= 1;
                    }
                    Sound_PlayBank2_2D(NCS_SE_SYS_MENU_CURSOR);
                }
            }
        }
        {
            int r5 = gMsgBoxLeft + MSG_CURSOR_OFFSET_X;
            int r4 = gMsgBoxTop + (gMsgChoicePositions[gMsgChoiceIndex] * MSG_CHOICE_LINE_PX) + MSG_CURSOR_OFFSET_Y;
            if (gGlobalTimer & (MSG_CURSOR_BLINK_FRAMES / gFrameStep)) {
                OAM::Render(0, &gMessageChoiceCursorBlink, r5, r4, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
            } else {
                OAM::Render(0, &gMessageChoiceCursor, r5, r4, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
            }
            return;
        }
    }
    case MSG_STATE_WAIT_PAGE: {
        if (((gSaveBlock.file.flags2 & FILE_FLAGS2_INTRO_DONE) && !IsCastleFallCutsceneRunning() &&
             IsButtonInputValid() != 0) ||
            gMsgScriptCloseRequest != 0) {
            gMsgTextCursor += 1;
            gMsgPageScrolls = 1;
            gMsgLineIndex = 0;
            gMsgScriptCloseRequest = 0;
            gMsgState = MSG_STATE_LAYOUT;
            Sound_PlayBank2_2D(NCS_SE_SYS_MESSAGEPASS);
        }
        if (!(gSaveBlock.file.flags2 & FILE_FLAGS2_INTRO_DONE)) {
            return;
        }
        {
            int r5 = ((gMsgBoxCenterX * 2) - MSG_WAIT_MARKER_INSET_X) - gMsgBoxLeft;
            int r4 = ((gMsgBoxCenterY * 2) + MSG_WAIT_MARKER_OFFSET_Y) - gMsgBoxTop;
            if (!(gGlobalTimer & (MSG_CURSOR_BLINK_FRAMES / gFrameStep))) {
                return;
            }
            if (gMsgBoxStyle != 0) {
                OAM::Render(0, &gMessageWaitMarkerTinted, r5, r4, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
            } else {
                OAM::Render(0, &gMessageWaitMarker, r5, r4, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
            }
            return;
        }
    }
    case MSG_STATE_WAIT_CLOSE: {
        if (((gSaveBlock.file.flags2 & FILE_FLAGS2_INTRO_DONE) && !IsCastleFallCutsceneRunning() &&
             IsButtonInputValid() != 0) ||
            gMsgScriptCloseRequest != 0) {
            gMsgClosing = 1;
            gMsgScriptCloseRequest = 0;
            gMsgState = MSG_STATE_CLOSED;
            if (IsCastleFallCutsceneRunning()) {
                return;
            }
            if (gMsgBoxStyle != 0) {
                Sound_PlayBank2_2D(NCS_SE_SYS_KANBAN_CLOSE);
                return;
            }
            Sound_PlayBank2_2D(NCS_SE_SYS_WIN_CLOSE);
        }
        return;
    }
    }
}
