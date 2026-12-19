#include "base_types.h"
#include "minigame/minigame_wipe.h"
#include "nitro/os/os_interrupts.h"
#include "nitro/os/os_irq_check.h"
#include "game/game_decls.h"
#include "msl/msl_core.h"
#include "nitro/os/os_cache_ops.h"
#include "nitro/gx/gx_vram_load.h"
#include "nitro/gx/gx_2d.h"
#include "nitro/hw/io_registers.h"
#include "nitro/gx/gx_display.h"
#include "nitro/mi/mi_memory_ops.h"

#define WIPE_V_STEP     0x53
#define WIPE_V_STEP_BACK 0x160

#define WIPE_SCREEN_WIDTH      256
#define WIPE_HALF_WIDTH        0x80
#define WIPE_BLEND_ALL_PLANES  0x3f
#define WIPE_FADE_BRIGHTNESS   0x10
#define WIPE_WINDOWS_AT_CENTRE 0x80807F7F

#define WIPE_INTERP_END   0x200000
#define WIPE_SCREEN_LINES 192
#define BLDCNT_EFFECT_BRIGHTNESS 0x80

void Wipe_HBlankHandler(void);

extern "C" {
u8 sStarWipeCloseColor[4] = {0xff, 0x7f, 0x00, 0x00};
u8 sStarWipeOpenColor[4] = {0xff, 0x7f, 0x00, 0x00};
u8 gWipeMainScreenOnly[0x18];
}
extern volatile u8  gWipeLineReady;
extern volatile u32 gWipeIrqTableIndex;
extern volatile u32 gWipeFillTableIndex;
int gWipeScanlineTables[2][WIPE_SCREEN_LINES];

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

dWipe_c::~dWipe_c()
{
    if (needsCleanup == 1)
        DisableWindows();
}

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

void Wipe_LatchTable(void) {
    gWipeIrqTableIndex = gWipeFillTableIndex;
    MI_CpuCopy32(&gWipeScanlineTables[gWipeIrqTableIndex][0], (int *)REG_WIN0H_ADDR, sizeof(u32));
    MI_CpuCopy32(&gWipeScanlineTables[gWipeIrqTableIndex][0], (int *)REG_DB_WIN0H_ADDR, sizeof(u32));
    gWipeLineReady = 1;
}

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
        pos = (int)(-0x6000000000LL / dur) + FX32_CONST(256);
        d64 = dur;
        step = (int)(0x100000000LL / d64);
        while (pos < 0) {
            if (i >= WIPE_SCREEN_LINES)
                break;
            pos += step;
            i++;
        }

        v = (int)(d64 * ((s64)pos * 0x532DLL) / 0x10000000000LL);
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

        v = (int)((s64)wipeInterp * 0x0F37292CLL / 0x100000000LL);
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

int dWipe_c::IsAtStart()
{
    if (type == WIPE_TYPE_FADE)
        return dFdBrightness_c::IsAtStart();
    return state == WIPE_STATE_IDLE || wipeInterp >= WIPE_INTERP_END;
}

int dWipe_c::IsAtEnd()
{
    if (type == WIPE_TYPE_FADE)
        return dFdBrightness_c::IsAtEnd();
    return state == WIPE_STATE_IDLE || wipeInterp <= 0;
}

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

dWipe_c gSceneWipe;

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

void dWipe_c::SetToEnd()
{
    dFdBrightness_c::SetToEnd();
}

void dWipe_c::SetToStart()
{
    dFdBrightness_c::SetToStart();
}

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
