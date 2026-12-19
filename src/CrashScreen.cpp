//cpp
/* Crash-screen input, drawing, and tiny print implementation. mwccarm emits
 * the bodies in reverse, so the print routines come first in source. */
#include "types.h"
#include "Heap.h"
#include "fBase_c.h"
#include "fListNode.h"
#include "fManager_c.h"
#include "msl/string.h"
#include "nitro/spi/pm.h"
#include "nitro/mb/mb.h"
#include "nitro/pad/pad.h"
#include "nitro/hw/registers.h"
#include "nitro/os/reset.h"
#include "nitro/gx/gx.h"
#include "nitro/gx/gx_vramcnt.h"
#include "nitro/gx/gx_load.h"
#include "nitro/gx/gx_bgcnt.h"
#include "nitro/gx/g2.h"
#include "nitro/mi/memory.h"
#include "dScene_c.h"
#include "nitro/hw/mmap_global.h"

#define CRASH_ROW_BUILD       0   /* row of the build time, at column CRASH_COL_BUILD */
#define CRASH_COL_BUILD       3
#define CRASH_COL_RIGHT       20  /* the registers, SPSR, CP15 and the time sit in the right half */
#define CRASH_ROW_ENTRANCE    2   /* gCurrentEntranceId */
#define CRASH_ROW_STAR        3   /* gCurrentStarId */
#define CRASH_ROW_AREA        4   /* gCurrentAreaId */
#define CRASH_ROW_LOOP_PROC   6
#define CRASH_ROW_PROFILE     7
#define CRASH_ROW_FILE_ID     8   /* gLastUsedFileID */
#define CRASH_ROW_IRQ         10
#define CRASH_ROW_WFS_STAT    11
#define CRASH_ROW_REGISTERS   3   /* the first register row; they run down from here */
#define CRASH_ROW_ASSERT_FILE 15  /* the assert's file and line */
#define CRASH_ROW_ASSERT_MSG  16
#define CRASH_ROW_ROOT_HEAP   20
#define CRASH_ROW_GAME_HEAP   21
#define CRASH_ROW_SPSR        20
#define CRASH_ROW_CP15        21
#define CRASH_ROW_TIME        23
#define CRASH_REGISTER_NAME_STRIDE 3 /* characters per register name in sCrashRegisterNames */

#define CRASH_COLS 32 /* the crash screen is a 32-column text grid */
#define CRASH_POS(row, col) ((row) * CRASH_COLS + (col))

#define CRASH_PRINT_BUFFER_SIZE 0x100
#define CRASH_NUM_LOOP_PROCS    6      /* fManager_c::m_nowLoopProc 1..5 */
#define CRASH_NO_ACTOR          0xffff /* no process running, no spawn */
#define CRASH_NUM_REGISTERS     17     /* r0..r15 and cpsr */
#define CRASH_SAVED_SPSR_INDEX  0x19   /* then cp15 */
#define CRASH_SCR_BLANK         0xff
#define CRASH_SCREEN_SIZE       0x800
#define CRASH_FONT_CHAR_SIZE    0x2000
#define CRASH_BACKDROP_COLOR    0x7c00 /* blue */
#define CRASH_FONT_PLTT_OFFSET  0x1a0
#define CRASH_FONT_PLTT_SIZE    0x60
#define CRASH_SCREEN_LINES      192

/* gCrashScreenUnlockStep: L+R+Left+A, release, Down+B, release,
 * Start+Select; the debug button skips straight to CRASH_STEP_INIT. */
#define CRASH_STEP_IDLE         0
#define CRASH_STEP_RELEASE_1    1
#define CRASH_STEP_DOWN_B       2
#define CRASH_STEP_RELEASE_2    3
#define CRASH_STEP_START_SELECT 4
#define CRASH_STEP_INIT         5
#define CRASH_STEP_SHOWN        6

extern "C" void PutPrintGlyph(unsigned short *dst, int glyph);
extern "C" int vsnprintf(char *s, size_t n, const char *format, char *arg);
extern "C" u64 Tick_GetMilliseconds(void);
extern "C" char *GetStageDebugName(void);
extern "C" int GetActorDebugName(unsigned int i);

extern u8 gDebugFontChars[];
extern u8 gFont2DNcl[];
extern signed char gCurrentSublevel;
extern u8 gCurrentEntranceId;
extern u8 gCurrentStarId;
extern signed char gCurrentAreaId;
extern void *gExecutingProcessNode;
extern u16 gCurrentSpawnID;
extern u8 gBaseCreationState;
extern unsigned int gLastUsedFileID;
extern int gWfsStat;
extern char sCrashTimeTemplate[];
/* These seven are contiguous and nondecreasing in size, so they survive
   mwccarm's .data sort. The format strings on either side do not. */
char sCrashHeaderString[4] = "EF ";
char sCrashStageNoFormat[16] = "StageNo %2d:%s";
char sCrashPlayerIdFormat[16] = "PlayerID %1d";
char sCrashLayerNoFormat[16] = "LayerNo  %1d";
char sCrashRoomNoFormat[16] = "RoomNo   %1d";
char sCrashLoopProcFormat[16] = "LoopProc %1u:%s";
char sCrashProfNameFormat[20] = "ProfName %u:%u:%s";
extern char sCrashFileIdFormat[], sCrashIrqFormat[], sCrashWfsStatFormat[], sCrashRegisterFormat[];
extern char sCrashSpsrFormat[], sCrashCp15Format[], sCrashNameValueFormat[], sCrashRootHeapFormat[];
extern char sCrashRootHeapBrokenString[], sCrashGameHeapFormat[], sCrashGameHeapBrokenString[], gBuildTimeString[];

typedef struct {
    char c[52];
} Buf52;
extern Buf52 sCrashRegisterNames;

u8 gCrashScreenUnlockStep;
u8 gCrashScreenShown;
char *gCrashAssertMessage;
int gCrashAssertLine;
int *gSavedRegisterValues;
int gCrashAssertFile;
u32 gCrashScreenPreviousKeys;
char gCrashScreenPrintBuffer[CRASH_PRINT_BUFFER_SIZE];

extern "C" void nds_print(unsigned short *dst, const char *str) {
    while (*str != 0) {
        PutPrintGlyph(dst++, *str++);
    }
}

extern "C" void nds_vprintf(unsigned short *dst, const char *fmt, char *args) {
    vsnprintf(gCrashScreenPrintBuffer, CRASH_PRINT_BUFFER_SIZE, fmt, args);
    nds_print(dst, gCrashScreenPrintBuffer);
}

extern "C" void nds_printf(unsigned short *dst, const char *fmt, ...) {
    char *args = (char *)(((u32)&fmt & ~3u) + 4);
    nds_vprintf(dst, fmt, args);
}

void nds_printt(unsigned short *dest, const char *str, int value) {
    int len = strlen(str);
    int c;
    unsigned short *p = dest + len;
    while (value != 0 && len != 0) {
        int out;
        len--;
        c = str[len];
        p--;
        if (c >= '0' && c <= '9') {
            out = value % (c - ('0' - 1));
            value = value / (c - ('0' - 1));
            out += '0';
        } else if (c >= 'a' && c <= 'z') {
            out = c;
        } else if (c >= 'A' && c <= 'Z') {
            out = c;
        } else {
            out = (int)(c);
        }
        PutPrintGlyph(p, (char)out);
    }
    if (len == 0)
        return;
    {
        unsigned short *q = dest + len;
        int space = ' ';
        do {
            q--;
            len--;
            PutPrintGlyph(q, space);
        } while (len != 0);
    }
}

void ShowCrashScreen(void) {
    u16 *scr = (u16 *)G2_GetBG1ScrPtr();
    int hp;
    int rr;
    int cc;

    nds_printt(scr + CRASH_POS(CRASH_ROW_TIME, CRASH_COL_RIGHT), sCrashTimeTemplate, (u32)Tick_GetMilliseconds());
    nds_print(scr, sCrashHeaderString);
    nds_print(scr + CRASH_POS(CRASH_ROW_BUILD, CRASH_COL_BUILD), gBuildTimeString);
    cc = gCurrentSublevel;
    nds_printf(scr + CRASH_POS(1, 0), sCrashStageNoFormat, cc, GetStageDebugName());
    nds_printf(scr + CRASH_POS(CRASH_ROW_ENTRANCE, 0), sCrashPlayerIdFormat, gCurrentEntranceId);
    nds_printf(scr + CRASH_POS(CRASH_ROW_STAR, 0), sCrashLayerNoFormat, gCurrentStarId);
    nds_printf(scr + CRASH_POS(CRASH_ROW_AREA, 0), sCrashRoomNoFormat, gCurrentAreaId);

    rr = fManager_c::m_nowLoopProc;
    if (rr != 0 && rr < CRASH_NUM_LOOP_PROCS)
        nds_printf(scr + CRASH_POS(CRASH_ROW_LOOP_PROC, 0), sCrashLoopProcFormat, rr, ProcessList::GetLoopProcName(rr));

    hp = (gExecutingProcessNode != 0) ? ((fLiNdBaPr_c *)gExecutingProcessNode)->owner->actorID : *&gCurrentSpawnID;
    if (hp != CRASH_NO_ACTOR) {
        int bb = gBaseCreationState;
        nds_printf(scr + CRASH_POS(CRASH_ROW_PROFILE, 0), sCrashProfNameFormat, hp, bb, GetActorDebugName(hp));
    }

    if (gLastUsedFileID != 0)
        nds_printf(scr + CRASH_POS(CRASH_ROW_FILE_ID, 0), sCrashFileIdFormat, gLastUsedFileID);

    {
        u32 dispb = REG_IF;
        u32 dispa = REG_IE;
        nds_printf(scr + CRASH_POS(CRASH_ROW_IRQ, 0), sCrashIrqFormat, dispa, dispb);
    }

    if (gWfsStat != 0)
        nds_printf(scr + CRASH_POS(CRASH_ROW_WFS_STAT, 0), sCrashWfsStatFormat, gWfsStat);

    {
        int *regs = gSavedRegisterValues;
        if (regs != 0) {
            Buf52 buf = sCrashRegisterNames;
            int i;
            int *tail;
            {
                i = 0;
                if (i < CRASH_NUM_REGISTERS)
                    do {
                        nds_printf(scr + CRASH_POS(i + CRASH_ROW_REGISTERS, 0) + CRASH_COL_RIGHT, sCrashRegisterFormat, &buf.c[i * CRASH_REGISTER_NAME_STRIDE],
                                   regs[i]);
                        i++;
                    } while (i < CRASH_NUM_REGISTERS);
            }
            tail = gSavedRegisterValues + CRASH_SAVED_SPSR_INDEX;
            nds_printf(scr + CRASH_POS(CRASH_ROW_SPSR, CRASH_COL_RIGHT), sCrashSpsrFormat, tail[0]);
            nds_printf(scr + CRASH_POS(CRASH_ROW_CP15, CRASH_COL_RIGHT), sCrashCp15Format, tail[1]);
        }
    }

    if (gCrashAssertFile != 0) {
        nds_printf(scr + CRASH_POS(CRASH_ROW_ASSERT_FILE, 0), sCrashNameValueFormat, gCrashAssertFile, gCrashAssertLine);
        nds_print(scr + CRASH_POS(CRASH_ROW_ASSERT_MSG, 0), gCrashAssertMessage);
    }

    if (Memory::rootHeapPtr->Intact()) {
        int mx = Memory::rootHeapPtr->MaxAllocationUnitSize();
        nds_printf(scr + CRASH_POS(CRASH_ROW_ROOT_HEAP, 0), sCrashRootHeapFormat, ((int)Memory::rootHeapPtr->heapSize - mx) / 1024,
                   mx / 1024);
    } else {
        nds_print(scr + CRASH_POS(CRASH_ROW_ROOT_HEAP, 0), sCrashRootHeapBrokenString);
    }

    if (GAME_HEAP_PTR->Intact()) {
        int mx = GAME_HEAP_PTR->MaxAllocationUnitSize();
        nds_printf(scr + CRASH_POS(CRASH_ROW_GAME_HEAP, 0), sCrashGameHeapFormat, ((int)GAME_HEAP_PTR->heapSize - mx) / 1024,
                   mx / 1024);
    } else {
        nds_print(scr + CRASH_POS(CRASH_ROW_ROOT_HEAP, 0), sCrashGameHeapBrokenString);
    }

    gCrashScreenShown = 1;
}

void ResetCrashScreen(void) {
    void *ptr = G2_GetBG1ScrPtr();
    volatile unsigned short val = CRASH_SCR_BLANK;
    MI_CpuFill16(ptr, val, CRASH_SCREEN_SIZE);
}

void InitCrashScreen(void) {
    dScene_c::ResetHardwareRegisters();
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetBankForBG(GX_VRAM_BG_128_D);
    GX_SetVisiblePlane(DISPLAY_LAYER_BG1);
    G2_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xf000,
                     GX_BG_CHARBASE_0x10000, GX_BG_EXTPLTT_01);
    GX_LoadBG1Char(gDebugFontChars, 0, CRASH_FONT_CHAR_SIZE);
    *(volatile short *)HW_BG_PLTT = CRASH_BACKDROP_COLOR;
    GX_LoadBGPltt(gFont2DNcl, CRASH_FONT_PLTT_OFFSET, CRASH_FONT_PLTT_SIZE);
    ResetCrashScreen();
    ShowCrashScreen();
    GX_DispOn();
    GXS_DispOff();
}

void RunCrashScreenFrame(void) {
    u32 cur;
    u32 old;
    u8 sel;
    u16 raw;

    raw = PAD_Read();
    cur = raw & PAD_KEYPORT_MASK;
    old = gCrashScreenPreviousKeys;
    gCrashScreenPreviousKeys = cur;
    old = cur & (old ^ cur);
    sel = gCrashScreenUnlockStep;

    switch (sel) {
    case CRASH_STEP_IDLE:
        if (old & PAD_BUTTON_DEBUG)
            gCrashScreenUnlockStep = CRASH_STEP_INIT;
        if (cur == (PAD_BUTTON_L | PAD_BUTTON_R | PAD_KEY_LEFT | PAD_BUTTON_A))
            gCrashScreenUnlockStep++;
        break;
    case CRASH_STEP_RELEASE_1:
        if (cur == 0)
            gCrashScreenUnlockStep = sel + 1;
        break;
    case CRASH_STEP_DOWN_B:
        if (cur & ~(PAD_KEY_DOWN | PAD_BUTTON_B)) {
            gCrashScreenUnlockStep = CRASH_STEP_IDLE;
            break;
        }
        if (cur == (PAD_KEY_DOWN | PAD_BUTTON_B))
            gCrashScreenUnlockStep = sel + 1;
        break;
    case CRASH_STEP_RELEASE_2:
        if (cur == 0)
            gCrashScreenUnlockStep = sel + 1;
        break;
    case CRASH_STEP_START_SELECT:
        if (cur & ~(PAD_BUTTON_START | PAD_BUTTON_SELECT)) {
            gCrashScreenUnlockStep = CRASH_STEP_IDLE;
            break;
        }
        if (cur == (PAD_BUTTON_START | PAD_BUTTON_SELECT))
            gCrashScreenUnlockStep = sel + 1;
        break;
    case CRASH_STEP_INIT:
        InitCrashScreen();
        gCrashScreenUnlockStep++;
    case CRASH_STEP_SHOWN:
        ShowCrashScreen();
        if ((cur & (PAD_BUTTON_L | PAD_BUTTON_R | PAD_BUTTON_START | PAD_BUTTON_SELECT)) ==
            (PAD_BUTTON_L | PAD_BUTTON_R | PAD_BUTTON_START | PAD_BUTTON_SELECT)) {
            if (!MB_IsMultiBootChild()) {
                OS_ResetSystem(0);
            } else {
                PM_ForceToPowerOff();
            }
        }
        if (old & PAD_BUTTON_A) {
            if (cur & PAD_BUTTON_SELECT) {
                mHeap::Heap_t *pa = Memory::rootHeapPtr;
                mHeap::Heap_t *pb = Memory::defaultHeapPtr;
                mHeap::Heap_t *pc = GAME_HEAP_PTR;
                if (cur & PAD_KEY_LEFT) {
                    pa->Rescue();
                } else if (cur & PAD_KEY_RIGHT) {
                    pc->Rescue();
                } else if (cur & PAD_KEY_UP) {
                    pb->Rescue();
                }
            }
        }
        break;
    }

    /* Wait for the next VBlank (line 192): out of this one, then into it. */
    while ((int)REG_VCOUNT >= CRASH_SCREEN_LINES) {
    }
    while ((int)REG_VCOUNT < CRASH_SCREEN_LINES) {
    }
}
