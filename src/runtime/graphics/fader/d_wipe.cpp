//cpp
/* The hardware screen wipe: dWipe_c, a
 * dFdColor_c child that closes or opens the screen through a star (type 0)
 * or a circle (type 2) instead of a plain colour fade (type 1). The shape is
 * the two hardware windows: each scanline's WIN0H/WIN1H come from a 4-byte
 * table entry that the HBlank IRQ copies in, and outside the windows only the
 * backdrop colour shows. A single static instance lives in BSS at
 * gSceneWipe; scenes pick the shape with SetType. The CPU builds the next
 * frame's table in one of the two 0x300-byte tables at gWipeScanlineTables while
 * the IRQ reads the other. mwccarm emits .text in reverse source order, so
 * the definitions below run ROM-descending.
 *
 * ~dWipe_c() is the key function: mwcc emits D2, D0 and D1 with the
 * definition, the cartridge keeps D0 and D1, and
 * the vtable/RTTI records land in .data.
 *
 * leftovers:
 * - the 0x400xxxx registers stay address-named. The table state
 *   (gWipeMainScreenOnly..gWipeScanlineTables) is shared with the Luigi
 *   minigame's iris, d_s_mg_luigi.cpp.
 */
#include "types.h"
#include "dWipe_c.h"
#include "nitro/os/interrupt.h"
#include "nitro/os/interrupt_check.h"
#include "decl_common.h"
#include "cstd.h"
#include "nitro/os/cache.h"
#include "nitro/gx/gx_load.h"
#include "nitro/gx/g2.h"
#include "nitro/hw/registers.h"
#include "nitro/gx/gx.h"
#include "nitro/mi/memory.h"

#define WIPE_V_STEP     0x53  /* v moves by this many 1/256 pixel per scanline in the rising sections */
#define WIPE_V_STEP_BACK 0x160 /* v moves back by this many 1/256 pixel per scanline in the second section */


#define WIPE_SCREEN_WIDTH      256
#define WIPE_HALF_WIDTH        0x80 /* window 0 covers the left half, window 1 the right */
#define WIPE_BLEND_ALL_PLANES  0x3f /* BG0-3, OBJ and the backdrop */
#define WIPE_FADE_BRIGHTNESS   0x10 /* the brightness the screen fades by: up for the star, down for the circle */
/* a scanline's four window edges with both windows meeting at the centre: win0 ends at 0x7f, win1 starts at 0x80 */
#define WIPE_WINDOWS_AT_CENTRE 0x80807F7F

/* wipeInterp runs from 0 to WIPE_INTERP_END (FX32_CONST(512)) over a wipe. */
#define WIPE_INTERP_END   0x200000
#define WIPE_SCREEN_LINES 192 /* one window entry per scanline */
/* BLDCNT bit 7: one of the two brightness effects (up or down) is on. */
#define BLDCNT_EFFECT_BRIGHTNESS 0x80

void Wipe_HBlankHandler(void);

extern "C" {
/* White backdrop colours the star wipe loads; the circle wipe's are
   sCircleWipeCloseColor and sCircleWipeOpenColor in .bss (black). Each
   symbol runs four bytes, up to _ZTS7dWipe_c. */
u8 sStarWipeCloseColor[4] = {0xff, 0x7f, 0x00, 0x00};
u8 sStarWipeOpenColor[4] = {0xff, 0x7f, 0x00, 0x00};
u8 gWipeMainScreenOnly[0x18]; /* display engine, then the line-ready flag, the two backdrop colours and the two table cursors */
}
extern volatile u8  gWipeLineReady;   /* the next HBlank has a fresh line */
extern volatile u32 gWipeIrqTableIndex;   /* table index the IRQ reads */
extern volatile u32 gWipeFillTableIndex;   /* table index the CPU fills */
int gWipeScanlineTables[2][WIPE_SCREEN_LINES];           /* the two 0x300-byte scanline tables */

/* NitroSDK's inline IME helpers (os/common/interrupt.h): each returns the
   previous master enable. File-local because an inline body in a shared
   header renumbers every includer's @NNN symbols. */
static inline int OS_DisableIrq(void) {
    u16 prep = REG_IME;
    REG_IME = 0;
    return prep;
}

static inline int OS_EnableIrq(void) {
    u16 prep = REG_IME;
    REG_IME = 1;
    return prep;
}

dWipe_c::dWipe_c() : dFdColor_c(0)
{
    Reset();
}

/* The destructor's one real obligation: if the windows are still armed,
   disarm them before the object goes away. */
dWipe_c::~dWipe_c()
{
    if (needsCleanup == 1)
        DisableWindows();
}

/* Disarm the windows: mask IME, drop the HBlank IRQ handler, clear the
   WIN0/WIN1/OBJWIN enables in both engines' DISPCNT, and if a type change
   was stashed mid-transition, commit it now. */
void dWipe_c::DisableWindows() {
    int enabled = OS_DisableIrq();
    OS_DisableIrqMask(OS_IE_H_BLANK);
    GX_HBlankIntr(0);
    OS_SetIrqFunction(OS_IE_H_BLANK, 0);
    if (enabled)
        OS_EnableIrq();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    if (typePending == 1) {
        type = pendingType;
        typePending = 0;
    }
}

/* Opening half of a wipe. Type 1 is the plain colour fade and the base owns
   it. `extra` is forwarded and not read; callers pass 0. */
int dWipe_c::SetBackwardTime(u32 frames, u32 extra) {
    if (type == WIPE_TYPE_FADE)
        return dFdBrightness_c::SetBackwardTime(frames, extra);

    if (state == WIPE_STATE_IDLE || state == WIPE_STATE_CLOSED) {
        int t;

        if (frames == 0) {
            wipeSpeed = FX32_CONST(512);
            wipeAccel = 0;
        } else {
            t = (type == WIPE_TYPE_STAR) ? WIPE_STAR_FRAMES : WIPE_FRAMES;
            wipeSpeed = WIPE_INTERP_END / t;
            wipeAccel = (wipeSpeed << 1) / t;
            wipeSpeed = 0;
        }

        if (type == WIPE_TYPE_CIRCLE) {
            DC_FlushRange(sCircleWipeOpenColor, sizeof(u16));
            GX_LoadBGPltt(sCircleWipeOpenColor, 0, sizeof(u16));
            GXS_LoadBGPltt(sCircleWipeOpenColor, 0, sizeof(u16));
        } else {
            DC_FlushRange(sStarWipeOpenColor, sizeof(u16));
            GX_LoadBGPltt(sStarWipeOpenColor, 0, sizeof(u16));
            GXS_LoadBGPltt(sStarWipeOpenColor, 0, sizeof(u16));
        }

        wipeInterp = 0;

        G2_SetWnd0Position(WIPE_HALF_WIDTH - 1, 0, WIPE_HALF_WIDTH - 1, WIPE_SCREEN_LINES);
        G2S_SetWnd0Position(WIPE_HALF_WIDTH - 1, 0, WIPE_HALF_WIDTH - 1, WIPE_SCREEN_LINES);
        G2_SetWnd1Position(WIPE_HALF_WIDTH, 0, WIPE_HALF_WIDTH, WIPE_SCREEN_LINES);
        G2S_SetWnd1Position(WIPE_HALF_WIDTH, 0, WIPE_HALF_WIDTH, WIPE_SCREEN_LINES);

        state = WIPE_STATE_OPENING;
        EnableWindows();

        {
            int enabled = OS_DisableIrq();
            OS_SetIrqFunction(OS_IE_H_BLANK, Wipe_HBlankHandler);
            OS_EnableIrqMask(OS_IE_H_BLANK);
            GX_HBlankIntr(1);
            if (enabled)
                OS_EnableIrq();
        }

        needsCleanup = 1;
        return 0;
    }

    if (state == WIPE_STATE_OPEN)
        return 1;
    state = WIPE_STATE_OPENING;
    return 0;
}

/* Vtable slot 4 -- starts the closing half of a wipe. Only meaningful from a
   resting state (0 or 2); type 1 is the plain colour fade and the base owns
   it. Loads the wipe's backdrop colour on both engines, arms the windows,
   then hands the per-scanline work to the HBlank IRQ with IME briefly masked
   around the install. */
int dWipe_c::SetForwardTime(u32 frames, u32 extra) {
    if (state == WIPE_STATE_IDLE || state == WIPE_STATE_OPEN) {
        int t;
        int enabled;

        if (type == WIPE_TYPE_FADE)
            return dFdBrightness_c::SetForwardTime(frames, extra);

        if (frames == 0) {
            wipeSpeed = -FX32_CONST(512);
            wipeAccel = 0;
        } else {
            t = (type == WIPE_TYPE_STAR) ? WIPE_STAR_FRAMES : WIPE_FRAMES;
            wipeSpeed = -WIPE_INTERP_END / t;
            wipeAccel = (-wipeSpeed << 1) / t;
            wipeSpeed = wipeSpeed << 1;
        }

        if (type == WIPE_TYPE_CIRCLE) {
            DC_FlushRange(sCircleWipeCloseColor, sizeof(u16));
            GX_LoadBGPltt(sCircleWipeCloseColor, 0, sizeof(u16));
            GXS_LoadBGPltt(sCircleWipeCloseColor, 0, sizeof(u16));
        } else {
            DC_FlushRange(sStarWipeCloseColor, sizeof(u16));
            GX_LoadBGPltt(sStarWipeCloseColor, 0, sizeof(u16));
            GXS_LoadBGPltt(sStarWipeCloseColor, 0, sizeof(u16));
        }

        wipeInterp = WIPE_INTERP_END;
        G2_SetWnd0Position(0, 0, WIPE_HALF_WIDTH - 1, WIPE_SCREEN_LINES);
        G2S_SetWnd0Position(0, 0, WIPE_HALF_WIDTH - 1, WIPE_SCREEN_LINES);
        G2_SetWnd1Position(WIPE_HALF_WIDTH, 0, WIPE_SCREEN_WIDTH - 1, WIPE_SCREEN_LINES);
        G2S_SetWnd1Position(WIPE_HALF_WIDTH, 0, WIPE_SCREEN_WIDTH - 1, WIPE_SCREEN_LINES);

        state = WIPE_STATE_CLOSING;
        EnableWindows();

        enabled = OS_DisableIrq();
        OS_SetIrqFunction(OS_IE_H_BLANK, Wipe_HBlankHandler);
        OS_EnableIrqMask(OS_IE_H_BLANK);
        GX_HBlankIntr(1);
        if (enabled)
            OS_EnableIrq();

        needsCleanup = 1;
        return 0;
    }

    if (state == WIPE_STATE_CLOSED)
        return 1;
    state = WIPE_STATE_CLOSING;
    return 0;
}

/* Arm the windows: everything shows inside WIN0/WIN1 (WININ), nothing but
   the backdrop outside them (WINOUT), and DISPCNT enables WIN0|WIN1 on the
   main engine, and on the sub engine unless gWipeMainScreenOnly is set. Then fill
   both tables back to back so the first HBlank reads a finished one, and
   clear BLDCNT if a brightness effect (bit 7) is still selected. */
void dWipe_c::EnableWindows() {
    unusedFlag = 1;

    G2_SetWnd0InsidePlane(GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 |
                              GX_WND_PLANEMASK_BG3 | GX_WND_PLANEMASK_OBJ,
                          1);
    G2S_SetWnd0InsidePlane(GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 |
                               GX_WND_PLANEMASK_BG3 | GX_WND_PLANEMASK_OBJ,
                           1);
    G2_SetWnd1InsidePlane(GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 |
                              GX_WND_PLANEMASK_BG3 | GX_WND_PLANEMASK_OBJ,
                          1);
    G2S_SetWnd1InsidePlane(GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 |
                               GX_WND_PLANEMASK_BG3 | GX_WND_PLANEMASK_OBJ,
                           1);

    G2_SetWndOutsidePlane(GX_WND_PLANEMASK_NONE, 0);
    G2S_SetWndOutsidePlane(GX_WND_PLANEMASK_NONE, 0);

    GX_SetVisibleWnd(GX_WNDMASK_W0 | GX_WNDMASK_W1);

    if (gWipeMainScreenOnly[0] != 0) {
        GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    } else {
        GXS_SetVisibleWnd(GX_WNDMASK_W0 | GX_WNDMASK_W1);
    }

    gWipeIrqTableIndex = 0;
    gWipeFillTableIndex = 0;
    BuildTable();

    gWipeIrqTableIndex = 1;
    gWipeFillTableIndex = 1;
    gWipeLineReady = 0;
    BuildTable();

    if ((REG_BLDCNT & BLDCNT_EFFECT_BRIGHTNESS) == BLDCNT_EFFECT_BRIGHTNESS)
        G2_BlendNone();
    if ((REG_DB_BLDCNT & BLDCNT_EFFECT_BRIGHTNESS) == BLDCNT_EFFECT_BRIGHTNESS)
        G2S_BlendNone();
}

/* Vtable slot 2. Type 1 is the plain colour fade and the base owns it.
   Otherwise this steps the wipe's own 20.12 ramp: state 1 runs it up to the
   halfway mark and hands over to state 2, state 3 runs it back down to zero
   and pins the blend brightness on both engines before settling in state 4.
   States 0/2/4 are resting and return early. */
void dWipe_c::AdvanceFade()
{
    if (type == WIPE_TYPE_FADE) {
        dFdColor_c::AdvanceFade();
        return;
    }
    switch (state) {
    case WIPE_STATE_IDLE:
        return;
    case WIPE_STATE_OPENING:
        wipeInterp += wipeSpeed;
        wipeSpeed += wipeAccel;
        if (wipeInterp >= WIPE_INTERP_END) {
            wipeInterp = WIPE_INTERP_END;
            needsCleanup = 0;
            DisableWindows();
            state = WIPE_STATE_OPEN;
        }
        break;
    case WIPE_STATE_OPEN:
        return;
    case WIPE_STATE_CLOSING:
        wipeInterp += wipeSpeed;
        wipeSpeed += wipeAccel;
        if (wipeInterp <= 0) {
            int b;
            wipeInterp = 0;
            needsCleanup = 0;
            b = (type == WIPE_TYPE_STAR) ? WIPE_FADE_BRIGHTNESS : -WIPE_FADE_BRIGHTNESS;
            G2_SetBlendBrightness(WIPE_BLEND_ALL_PLANES, b);
            G2S_SetBlendBrightness(WIPE_BLEND_ALL_PLANES, b);
            DisableWindows();
            state = WIPE_STATE_CLOSED;
        }
        break;
    case WIPE_STATE_CLOSED:
    default:
        return;
    }
    BuildTable();
}

/* Latch the staged table into the IRQ-visible index and seed both engines'
   line-0 windows from it. */
void Wipe_LatchTable(void) {
    gWipeIrqTableIndex = gWipeFillTableIndex;
    MI_CpuCopy32(&gWipeScanlineTables[gWipeIrqTableIndex][0], (int *)REG_WIN0H_ADDR, sizeof(u32));
    MI_CpuCopy32(&gWipeScanlineTables[gWipeIrqTableIndex][0], (int *)REG_DB_WIN0H_ADDR, sizeof(u32));
    gWipeLineReady = 1;
}

/* The HBlank handler, installed for IRQ bit 2 while a wipe runs. Past the
   last visible line it latches the next table, once per frame; on a visible
   line it copies that scanline's 4-byte entry into both engines' WIN0H and
   WIN1H. */
void Wipe_HBlankHandler(void) {
    int line;

    OS_SetIrqCheckFlag(OS_IE_H_BLANK);

    line = REG_VCOUNT + 1;

    if (line >= WIPE_SCREEN_LINES) {
        if (gWipeLineReady != 1)
            Wipe_LatchTable();
        return;
    }

    if ((REG_DISPSTAT & DISPSTAT_HBLANK) == 0)
        return;

    MI_CpuCopy32(&gWipeScanlineTables[gWipeIrqTableIndex][line], (int *)REG_WIN0H_ADDR, sizeof(u32));
    MI_CpuCopy32(&gWipeScanlineTables[gWipeIrqTableIndex][line], (int *)REG_DB_WIN0H_ADDR, sizeof(u32));

    gWipeLineReady = 0;
}

void dWipe_c::BuildTable() {
    if (type == WIPE_TYPE_CIRCLE)
        BuildCircleTable();
    else
        BuildStarTable();
}

/* The type-0 table: a five-pointed star, one window-edge entry per scanline
   (192), built into whichever 0x300 table the IRQ is not reading. After the
   empty-window fill (0x80807F7F), four line segments step down the star; their
   ends sit at 0.382, 0.618, 0.764 and 1.0 of its height, which are a regular
   star's vertex heights. Each writes a left edge clamped to 0..0x7F and its
   mirror 0x100 - edge; the last segment has two spans per line (the legs,
   WIN1 and WIN0). The step is 2^32/wipeInterp; then flush the pair. The
   fill value goes through a stack slot in the ROM (as MI_CpuFill32's does in
   OS_CreateThread), hence the volatile. */
void dWipe_c::BuildStarTable() {
    volatile int fill;
    int idx;
    int i;
    int pos;
    int step;
    struct WindowEdges {
        u8 win0Right, win0Left, win1Right, win1Left;
    } *buf;
    int dur;
    int v, w;
    int a, b;
    s64 d64;

    idx = gWipeIrqTableIndex == 0;
    buf = (struct WindowEdges *)&gWipeScanlineTables[idx];
    fill = WIPE_WINDOWS_AT_CENTRE;
    i = 0;
    MI_CpuFill32(buf, fill, sizeof(gWipeScanlineTables[0]));

    dur = wipeInterp;
    if (dur > 0) {
        pos = (int)(-0x6000000000LL / dur) + FX32_CONST(256); // -0x60 * 2^32 / dur, as 64-bit fixed point
        d64 = dur;
        step = (int)(0x100000000LL / d64); // 2^32 / dur
        while (pos < 0) {
            if (i >= WIPE_SCREEN_LINES)
                break;
            pos += step;
            i++;
        }

        v = (int)(d64 * ((s64)pos * 0x532DLL) / 0x10000000000LL); // curve constant 0x532D, result scaled by 2^40
        while (pos < FX32_CONST(176.875)) {
            if (i >= WIPE_SCREEN_LINES)
                break;
            v += WIPE_V_STEP;
            a = ((WIPE_HALF_WIDTH << 8) - v) / 256;
            if (a < 0) a = 0;
            if (a > WIPE_HALF_WIDTH - 1) a = WIPE_HALF_WIDTH - 1;
            buf[i].win1Left = a;
            buf[i].win0Right = WIPE_SCREEN_WIDTH - buf[i].win1Left;
            pos += step;
            i++;
        }

        v = (int)((s64)wipeInterp * 0x0F37292CLL / 0x100000000LL); // curve constant 0x0F37292C, result scaled by 2^32
        while (pos < FX32_CONST(286.125)) {
            if (i >= WIPE_SCREEN_LINES)
                break;
            v -= WIPE_V_STEP_BACK;
            a = ((WIPE_HALF_WIDTH << 8) - v) / 256;
            if (a < 0) a = 0;
            if (a > WIPE_HALF_WIDTH - 1) a = WIPE_HALF_WIDTH - 1;
            buf[i].win1Left = a;
            buf[i].win0Right = WIPE_SCREEN_WIDTH - buf[i].win1Left;
            pos += step;
            i++;
        }

        while (pos < FX32_CONST(353.8125)) {
            if (i >= WIPE_SCREEN_LINES)
                break;
            v += WIPE_V_STEP;
            a = ((WIPE_HALF_WIDTH << 8) - v) / 256;
            if (a < 0) a = 0;
            if (a > WIPE_HALF_WIDTH - 1) a = WIPE_HALF_WIDTH - 1;
            buf[i].win1Left = a;
            buf[i].win0Right = WIPE_SCREEN_WIDTH - buf[i].win1Left;
            pos += step;
            i++;
        }

        w = 0;
        while (pos < FX32_CONST(463.125)) {
            if (i >= WIPE_SCREEN_LINES)
                break;
            v += WIPE_V_STEP;
            w += WIPE_V_STEP_BACK;
            a = ((WIPE_HALF_WIDTH << 8) - v) / 256;
            b = ((WIPE_HALF_WIDTH << 8) - w) / 256;
            if (a < 0) a = 0;
            if (a > WIPE_HALF_WIDTH - 1) a = WIPE_HALF_WIDTH - 1;
            if (b < a) b = a;
            if (b > WIPE_HALF_WIDTH - 1) b = WIPE_HALF_WIDTH - 1;
            buf[i].win1Left = a;
            buf[i].win1Right = b;
            buf[i].win0Left = WIPE_SCREEN_WIDTH - buf[i].win1Right;
            buf[i].win0Right = WIPE_SCREEN_WIDTH - buf[i].win1Left;
            pos += step;
            i++;
        }
    }

    DC_FlushRange(gWipeScanlineTables, sizeof(gWipeScanlineTables));
    gWipeFillTableIndex = idx;
}

/* The type-2 table: a circle. Lines inside the radius get edges at
   0x80 -/+ the chord's half-width (a square root); the bottom half mirrors
   the top. */
void dWipe_c::BuildCircleTable() {
    int idx;
    int radius;
    int i;
    int start, diameter;
    struct WindowEdges {
        u8 win0Right, win0Left, win1Right, win1Left;
    } *buf;
    int src;
    int j;
    volatile int fill;

    idx = gWipeIrqTableIndex == 0;
    fill = WIPE_WINDOWS_AT_CENTRE;
    buf = (struct WindowEdges *)&gWipeScanlineTables[idx];

    MI_CpuFill32(buf, fill, sizeof(gWipeScanlineTables[0]));

    radius = wipeInterp >> 0xc;
    start = WIPE_SCREEN_LINES / 2 - radius;
    diameter = radius << 1;
    for (i = 0; i < WIPE_SCREEN_LINES / 2; i++) {
        if (start <= i) {
            int a = i - WIPE_SCREEN_LINES / 2 + radius;
            int s = cstd::sqrt((a * (diameter - a)));
            int lo = WIPE_HALF_WIDTH - s;
            int hi = s + WIPE_HALF_WIDTH;
            if (lo < 0)
                lo = 0;
            if (hi > WIPE_SCREEN_WIDTH - 1)
                hi = 0;
            buf[i].win1Left = (u8)lo;
            buf[i].win0Right = (u8)hi;
        }
    }

    src = WIPE_SCREEN_LINES / 2 - 1;
    for (j = 0; j < WIPE_SCREEN_LINES / 2; j++) {
        buf[j + WIPE_SCREEN_LINES / 2].win0Right = buf[src].win0Right;
        buf[j + WIPE_SCREEN_LINES / 2].win1Left = buf[src].win1Left;
        src--;
    }

    DC_FlushRange(gWipeScanlineTables, sizeof(gWipeScanlineTables));
    gWipeFillTableIndex = idx;
}

/* Vtable slot 5. Type 1 is the plain brightness fade, which the base answers.
   Otherwise a wipe is "at start" whenever its state machine is idle, or its
   own ramp has not passed the halfway mark. */
int dWipe_c::IsAtStart()
{
    if (type == WIPE_TYPE_FADE)
        return dFdBrightness_c::IsAtStart();
    return state == WIPE_STATE_IDLE || wipeInterp >= WIPE_INTERP_END;
}

/* Vtable slot 6. Mirror of IsAtStart: an idle state machine counts as
   finished, and otherwise the wipe is done once its ramp has run to zero. */
int dWipe_c::IsAtEnd()
{
    if (type == WIPE_TYPE_FADE)
        return dFdBrightness_c::IsAtEnd();
    return state == WIPE_STATE_IDLE || wipeInterp <= 0;
}

/* Vtable slot 7. `type == 1` defers straight back to the base through a
   qualified call -- an unqualified one would dispatch through this object's
   own vptr and land back here. Otherwise the answer composes this object's
   own slots 5 and 6, which stay virtual dispatches. */
int dWipe_c::IsBetweenStartAndEnd()
{
    if (type == WIPE_TYPE_FADE)
        return dFdBrightness_c::IsBetweenStartAndEnd();

    if (!IsAtStart()) {
        if (IsAtEnd() == 0)
            return 1;
    }
    return 0;
}

/* The wipe singleton. A namespace-scope object with a constructor and a
   destructor, so mwcc emits __sinit_d_wipe.cpp to build it and register
   ~dWipe_c() (was the handwritten __sinit_02074f80). The minigame
   overlays reach it through the declaration in dWipe_c.h. */
dWipe_c gSceneWipe;

/* Scene-side wipe reset: disarm live windows, then return the singleton to
   its idle state. */
void Wipe_Reset(void) {
    if (gSceneWipe.needsCleanup == 1)
        gSceneWipe.DisableWindows();
    gSceneWipe.Reset();
}

void dWipe_c::Reset() {
    needsCleanup = 0;
    unusedFlag = 1;
    state = WIPE_STATE_IDLE;
    wipeInterp = 0;
    wipeSpeed = 0;
    wipeAccel = 0;
    type = WIPE_TYPE_STAR;
    pendingType = type;
    typePending = 0;
}

/* Vtable slot 8. A pure veneer to the base: the wipe has no end state of its
   own. The qualified call keeps it a direct `bl` instead of a virtual
   dispatch back into this same slot. */
void dWipe_c::SetToEnd()
{
    dFdBrightness_c::SetToEnd();
}

/* Vtable slot 9, same shape as slot 8. */
void dWipe_c::SetToStart()
{
    dFdBrightness_c::SetToStart();
}

/* Request a new wipe `type`. A mid-transition request is stashed into
   pendingType/typePending and committed by DisableWindows when the current leg ends;
   outside a transition it lands directly. */
int dWipe_c::SetType(int arg) {
    if (arg == type) {
        typePending = 0;
        return 0;
    }
    if (IsBetweenStartAndEnd()) {
        pendingType = arg;
        typePending = 1;
        return 1;
    }
    type = arg;
    typePending = 0;
    return 0;
}
