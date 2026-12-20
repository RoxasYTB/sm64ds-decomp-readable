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

void wipe_h_blank_handler(void);

extern "C" {
u8 s_star_wipe_close_color[4] = { 0xff, 0x7f, 0x00, 0x00 };
u8 s_star_wipe_open_color[4] = { 0xff, 0x7f, 0x00, 0x00 };
u8 g_wipe_main_screen_only[0x18];
}
extern volatile u8 g_wipe_line_ready;
extern volatile u32 g_wipe_irq_table_index;
extern volatile u32 g_wipe_fill_table_index;
int g_wipe_scanline_tables[2][WIPE_SCREEN_LINES];

static inline int OS_DisableIrq(void)
{
    u16 prep = REG_IME;
    REG_IME = 0;
    return prep;
}

static inline int OS_EnableIrq(void)
{
    u16 prep = REG_IME;
    REG_IME = 1;
    return prep;
}

dWipe_c::dWipe_c()
    : dFdColor_c(0)
{
    reset();
}

dWipe_c::~dWipe_c()
{
    if (needs_cleanup == 1)
        disable_windows();
}

void dWipe_c::disable_windows()
{
    int saved_irq = OS_DisableIrq();
    OS_DisableIrqMask(OS_IE_H_BLANK);
    GX_HBlankIntr(0);
    OS_SetIrqFunction(OS_IE_H_BLANK, 0);
    if (saved_irq)
        OS_EnableIrq();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    if (type_pending == 1) {
        type = pending_type;
        type_pending = 0;
    }
}

int dWipe_c::set_backward_time(u32 frames, u32 extra)
{
    if (type == WIPE_TYPE_FADE)
        return dFdBrightness_c::set_backward_time(frames, extra);

    if (state == WIPE_STATE_IDLE || state == WIPE_STATE_CLOSED) {
        int t;

        if (frames == 0) {
            wipe_speed = FX32_CONST(512);
            wipe_accel = 0;
        } else {
            t = (type == WIPE_TYPE_STAR) ? WIPE_STAR_FRAMES : WIPE_FRAMES;
            wipe_speed = WIPE_INTERP_END / t;
            wipe_accel = (wipe_speed << 1) / t;
            wipe_speed = 0;
        }

        if (type == WIPE_TYPE_CIRCLE) {
            DC_FlushRange(s_circle_wipe_open_color, sizeof(u16));
            GX_LoadBGPltt(s_circle_wipe_open_color, 0, sizeof(u16));
            GXS_LoadBGPltt(s_circle_wipe_open_color, 0, sizeof(u16));
        } else {
            DC_FlushRange(s_star_wipe_open_color, sizeof(u16));
            GX_LoadBGPltt(s_star_wipe_open_color, 0, sizeof(u16));
            GXS_LoadBGPltt(s_star_wipe_open_color, 0, sizeof(u16));
        }

        wipe_interp = 0;

        G2_SetWnd0Position(WIPE_HALF_WIDTH - 1, 0, WIPE_HALF_WIDTH - 1, WIPE_SCREEN_LINES);
        G2S_SetWnd0Position(WIPE_HALF_WIDTH - 1, 0, WIPE_HALF_WIDTH - 1, WIPE_SCREEN_LINES);
        G2_SetWnd1Position(WIPE_HALF_WIDTH, 0, WIPE_HALF_WIDTH, WIPE_SCREEN_LINES);
        G2S_SetWnd1Position(WIPE_HALF_WIDTH, 0, WIPE_HALF_WIDTH, WIPE_SCREEN_LINES);

        state = WIPE_STATE_OPENING;
        enable_windows();

        {
            int saved_irq = OS_DisableIrq();
            OS_SetIrqFunction(OS_IE_H_BLANK, wipe_h_blank_handler);
            OS_EnableIrqMask(OS_IE_H_BLANK);
            GX_HBlankIntr(1);
            if (saved_irq)
                OS_EnableIrq();
        }

        needs_cleanup = 1;
        return 0;
    }

    if (state == WIPE_STATE_OPEN)
        return 1;
    state = WIPE_STATE_OPENING;
    return 0;
}

int dWipe_c::set_forward_time(u32 frames, u32 extra)
{
    if (state == WIPE_STATE_IDLE || state == WIPE_STATE_OPEN) {
        int t;
        int saved_irq;

        if (type == WIPE_TYPE_FADE)
            return dFdBrightness_c::set_forward_time(frames, extra);

        if (frames == 0) {
            wipe_speed = -FX32_CONST(512);
            wipe_accel = 0;
        } else {
            t = (type == WIPE_TYPE_STAR) ? WIPE_STAR_FRAMES : WIPE_FRAMES;
            wipe_speed = -WIPE_INTERP_END / t;
            wipe_accel = (-wipe_speed << 1) / t;
            wipe_speed = wipe_speed << 1;
        }

        if (type == WIPE_TYPE_CIRCLE) {
            DC_FlushRange(s_circle_wipe_close_color, sizeof(u16));
            GX_LoadBGPltt(s_circle_wipe_close_color, 0, sizeof(u16));
            GXS_LoadBGPltt(s_circle_wipe_close_color, 0, sizeof(u16));
        } else {
            DC_FlushRange(s_star_wipe_close_color, sizeof(u16));
            GX_LoadBGPltt(s_star_wipe_close_color, 0, sizeof(u16));
            GXS_LoadBGPltt(s_star_wipe_close_color, 0, sizeof(u16));
        }

        wipe_interp = WIPE_INTERP_END;
        G2_SetWnd0Position(0, 0, WIPE_HALF_WIDTH - 1, WIPE_SCREEN_LINES);
        G2S_SetWnd0Position(0, 0, WIPE_HALF_WIDTH - 1, WIPE_SCREEN_LINES);
        G2_SetWnd1Position(WIPE_HALF_WIDTH, 0, WIPE_SCREEN_WIDTH - 1, WIPE_SCREEN_LINES);
        G2S_SetWnd1Position(WIPE_HALF_WIDTH, 0, WIPE_SCREEN_WIDTH - 1, WIPE_SCREEN_LINES);

        state = WIPE_STATE_CLOSING;
        enable_windows();

        saved_irq = OS_DisableIrq();
        OS_SetIrqFunction(OS_IE_H_BLANK, wipe_h_blank_handler);
        OS_EnableIrqMask(OS_IE_H_BLANK);
        GX_HBlankIntr(1);
        if (saved_irq)
            OS_EnableIrq();

        needs_cleanup = 1;
        return 0;
    }

    if (state == WIPE_STATE_CLOSED)
        return 1;
    state = WIPE_STATE_CLOSING;
    return 0;
}

void dWipe_c::enable_windows()
{
    unused_flag = 1;

    G2_SetWnd0InsidePlane(
            GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 | GX_WND_PLANEMASK_BG3
                    | GX_WND_PLANEMASK_OBJ,
            1
    );
    G2S_SetWnd0InsidePlane(
            GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 | GX_WND_PLANEMASK_BG3
                    | GX_WND_PLANEMASK_OBJ,
            1
    );
    G2_SetWnd1InsidePlane(
            GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 | GX_WND_PLANEMASK_BG3
                    | GX_WND_PLANEMASK_OBJ,
            1
    );
    G2S_SetWnd1InsidePlane(
            GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 | GX_WND_PLANEMASK_BG3
                    | GX_WND_PLANEMASK_OBJ,
            1
    );

    G2_SetWndOutsidePlane(GX_WND_PLANEMASK_NONE, 0);
    G2S_SetWndOutsidePlane(GX_WND_PLANEMASK_NONE, 0);

    GX_SetVisibleWnd(GX_WNDMASK_W0 | GX_WNDMASK_W1);

    if (g_wipe_main_screen_only[0] != 0) {
        GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    } else {
        GXS_SetVisibleWnd(GX_WNDMASK_W0 | GX_WNDMASK_W1);
    }

    g_wipe_irq_table_index = 0;
    g_wipe_fill_table_index = 0;
    build_table();

    g_wipe_irq_table_index = 1;
    g_wipe_fill_table_index = 1;
    g_wipe_line_ready = 0;
    build_table();

    if ((REG_BLDCNT & BLDCNT_EFFECT_BRIGHTNESS) == BLDCNT_EFFECT_BRIGHTNESS)
        G2_BlendNone();
    if ((REG_DB_BLDCNT & BLDCNT_EFFECT_BRIGHTNESS) == BLDCNT_EFFECT_BRIGHTNESS)
        G2S_BlendNone();
}

void dWipe_c::advance_fade()
{
    if (type == WIPE_TYPE_FADE) {
        dFdColor_c::advance_fade();
        return;
    }
    switch (state) {
        case WIPE_STATE_IDLE:
            return;
        case WIPE_STATE_OPENING:
            wipe_interp += wipe_speed;
            wipe_speed += wipe_accel;
            if (wipe_interp >= WIPE_INTERP_END) {
                wipe_interp = WIPE_INTERP_END;
                needs_cleanup = 0;
                disable_windows();
                state = WIPE_STATE_OPEN;
            }
            break;
        case WIPE_STATE_OPEN:
            return;
        case WIPE_STATE_CLOSING:
            wipe_interp += wipe_speed;
            wipe_speed += wipe_accel;
            if (wipe_interp <= 0) {
                int b;
                wipe_interp = 0;
                needs_cleanup = 0;
                b = (type == WIPE_TYPE_STAR) ? WIPE_FADE_BRIGHTNESS : -WIPE_FADE_BRIGHTNESS;
                G2_SetBlendBrightness(WIPE_BLEND_ALL_PLANES, b);
                G2S_SetBlendBrightness(WIPE_BLEND_ALL_PLANES, b);
                disable_windows();
                state = WIPE_STATE_CLOSED;
            }
            break;
        case WIPE_STATE_CLOSED:
        default:
            return;
    }
    build_table();
}

void wipe_latch_table(void)
{
    g_wipe_irq_table_index = g_wipe_fill_table_index;
    MI_CpuCopy32(&g_wipe_scanline_tables[g_wipe_irq_table_index][0], (int*)REG_WIN0H_ADDR, sizeof(u32));
    MI_CpuCopy32(&g_wipe_scanline_tables[g_wipe_irq_table_index][0], (int*)REG_DB_WIN0H_ADDR, sizeof(u32));
    g_wipe_line_ready = 1;
}

void wipe_h_blank_handler(void)
{
    int line;

    OS_SetIrqCheckFlag(OS_IE_H_BLANK);

    line = REG_VCOUNT + 1;

    if (line >= WIPE_SCREEN_LINES) {
        if (g_wipe_line_ready != 1)
            wipe_latch_table();
        return;
    }

    if ((REG_DISPSTAT & DISPSTAT_HBLANK) == 0)
        return;

    MI_CpuCopy32(&g_wipe_scanline_tables[g_wipe_irq_table_index][line], (int*)REG_WIN0H_ADDR, sizeof(u32));
    MI_CpuCopy32(&g_wipe_scanline_tables[g_wipe_irq_table_index][line], (int*)REG_DB_WIN0H_ADDR, sizeof(u32));

    g_wipe_line_ready = 0;
}

void dWipe_c::build_table()
{
    if (type == WIPE_TYPE_CIRCLE)
        build_circle_table();
    else
        build_star_table();
}

void dWipe_c::build_star_table()
{
    volatile int fill;
    int idx;
    int i;
    int pos;
    int step;
    struct WindowEdges {
        u8 win0_right, win0_left, win1_right, win1_left;
    }* buf;
    int dur;
    int v, w;
    int a, b;
    s64 duration_wide;

    idx = g_wipe_irq_table_index == 0;
    buf = (struct WindowEdges*)&g_wipe_scanline_tables[idx];
    fill = WIPE_WINDOWS_AT_CENTRE;
    i = 0;
    MI_CpuFill32(buf, fill, sizeof(g_wipe_scanline_tables[0]));

    dur = wipe_interp;
    if (dur > 0) {
        pos = (int)(-0x6000000000LL / dur) + FX32_CONST(256);
        duration_wide = dur;
        step = (int)(0x100000000LL / duration_wide);
        while (pos < 0) {
            if (i >= WIPE_SCREEN_LINES)
                break;
            pos += step;
            i++;
        }

        v = (int)(duration_wide * ((s64)pos * 0x532DLL) / 0x10000000000LL);
        while (pos < FX32_CONST(176.875)) {
            if (i >= WIPE_SCREEN_LINES)
                break;
            v += WIPE_V_STEP;
            a = ((WIPE_HALF_WIDTH << 8) - v) / 256;
            if (a < 0)
                a = 0;
            if (a > WIPE_HALF_WIDTH - 1)
                a = WIPE_HALF_WIDTH - 1;
            buf[i].win1_left = a;
            buf[i].win0_right = WIPE_SCREEN_WIDTH - buf[i].win1_left;
            pos += step;
            i++;
        }

        v = (int)((s64)wipe_interp * 0x0F37292CLL / 0x100000000LL);
        while (pos < FX32_CONST(286.125)) {
            if (i >= WIPE_SCREEN_LINES)
                break;
            v -= WIPE_V_STEP_BACK;
            a = ((WIPE_HALF_WIDTH << 8) - v) / 256;
            if (a < 0)
                a = 0;
            if (a > WIPE_HALF_WIDTH - 1)
                a = WIPE_HALF_WIDTH - 1;
            buf[i].win1_left = a;
            buf[i].win0_right = WIPE_SCREEN_WIDTH - buf[i].win1_left;
            pos += step;
            i++;
        }

        while (pos < FX32_CONST(353.8125)) {
            if (i >= WIPE_SCREEN_LINES)
                break;
            v += WIPE_V_STEP;
            a = ((WIPE_HALF_WIDTH << 8) - v) / 256;
            if (a < 0)
                a = 0;
            if (a > WIPE_HALF_WIDTH - 1)
                a = WIPE_HALF_WIDTH - 1;
            buf[i].win1_left = a;
            buf[i].win0_right = WIPE_SCREEN_WIDTH - buf[i].win1_left;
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
            if (a < 0)
                a = 0;
            if (a > WIPE_HALF_WIDTH - 1)
                a = WIPE_HALF_WIDTH - 1;
            if (b < a)
                b = a;
            if (b > WIPE_HALF_WIDTH - 1)
                b = WIPE_HALF_WIDTH - 1;
            buf[i].win1_left = a;
            buf[i].win1_right = b;
            buf[i].win0_left = WIPE_SCREEN_WIDTH - buf[i].win1_right;
            buf[i].win0_right = WIPE_SCREEN_WIDTH - buf[i].win1_left;
            pos += step;
            i++;
        }
    }

    DC_FlushRange(g_wipe_scanline_tables, sizeof(g_wipe_scanline_tables));
    g_wipe_fill_table_index = idx;
}

void dWipe_c::build_circle_table()
{
    int idx;
    int radius;
    int i;
    int start, diameter;
    struct WindowEdges {
        u8 win0_right, win0_left, win1_right, win1_left;
    }* buf;
    int src;
    int j;
    volatile int fill;

    idx = g_wipe_irq_table_index == 0;
    fill = WIPE_WINDOWS_AT_CENTRE;
    buf = (struct WindowEdges*)&g_wipe_scanline_tables[idx];

    MI_CpuFill32(buf, fill, sizeof(g_wipe_scanline_tables[0]));

    radius = wipe_interp >> 0xc;
    start = WIPE_SCREEN_LINES / 2 - radius;
    diameter = radius << 1;
    for (i = 0; i < WIPE_SCREEN_LINES / 2; i++) {
        if (start <= i) {
            int a = i - WIPE_SCREEN_LINES / 2 + radius;
            int s = CoreLib::sqrt((a * (diameter - a)));
            int lo = WIPE_HALF_WIDTH - s;
            int hi = s + WIPE_HALF_WIDTH;
            if (lo < 0)
                lo = 0;
            if (hi > WIPE_SCREEN_WIDTH - 1)
                hi = 0;
            buf[i].win1_left = (u8)lo;
            buf[i].win0_right = (u8)hi;
        }
    }

    src = WIPE_SCREEN_LINES / 2 - 1;
    for (j = 0; j < WIPE_SCREEN_LINES / 2; j++) {
        buf[j + WIPE_SCREEN_LINES / 2].win0_right = buf[src].win0_right;
        buf[j + WIPE_SCREEN_LINES / 2].win1_left = buf[src].win1_left;
        src--;
    }

    DC_FlushRange(g_wipe_scanline_tables, sizeof(g_wipe_scanline_tables));
    g_wipe_fill_table_index = idx;
}

int dWipe_c::is_at_start()
{
    if (type == WIPE_TYPE_FADE)
        return dFdBrightness_c::is_at_start();
    return state == WIPE_STATE_IDLE || wipe_interp >= WIPE_INTERP_END;
}

int dWipe_c::is_at_end()
{
    if (type == WIPE_TYPE_FADE)
        return dFdBrightness_c::is_at_end();
    return state == WIPE_STATE_IDLE || wipe_interp <= 0;
}

int dWipe_c::is_between_start_and_end()
{
    if (type == WIPE_TYPE_FADE)
        return dFdBrightness_c::is_between_start_and_end();

    if (!is_at_start()) {
        if (is_at_end() == 0)
            return 1;
    }
    return 0;
}

dWipe_c g_scene_wipe;

void wipe_reset(void)
{
    if (g_scene_wipe.needs_cleanup == 1)
        g_scene_wipe.disable_windows();
    g_scene_wipe.reset();
}

void dWipe_c::reset()
{
    needs_cleanup = 0;
    unused_flag = 1;
    state = WIPE_STATE_IDLE;
    wipe_interp = 0;
    wipe_speed = 0;
    wipe_accel = 0;
    type = WIPE_TYPE_STAR;
    pending_type = type;
    type_pending = 0;
}

void dWipe_c::set_to_end()
{
    dFdBrightness_c::set_to_end();
}

void dWipe_c::set_to_start()
{
    dFdBrightness_c::set_to_start();
}

int dWipe_c::set_type(int arg)
{
    if (arg == type) {
        type_pending = 0;
        return 0;
    }
    if (is_between_start_and_end()) {
        pending_type = arg;
        type_pending = 1;
        return 1;
    }
    type = arg;
    type_pending = 0;
    return 0;
}
