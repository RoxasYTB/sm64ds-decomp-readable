#include "base_types.h"
#include "engine/math/unit_scales.h"
#include "menu/core/transition_state.h"
#include "menu/core/menu_memory.h"
#include "nitro/gx/gx_2d.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/hw/io_registers.h"
#include "menu/core/menu_transitions.h"

#define TRANSITION_MOSAIC_H_MASK  0x0f
#define TRANSITION_MOSAIC_V_MASK  0xf0
#define TRANSITION_MOSAIC_V_SHIFT 4

void Ov007Transition::apply_mosaic(int t)
{
    unsigned char from = fx.mosaic.from;
    unsigned char to = fx.mosaic.to;
    int lo_from = from & TRANSITION_MOSAIC_H_MASK;
    unsigned int flags = planes;
    int hi_from = (from & TRANSITION_MOSAIC_V_MASK) >> TRANSITION_MOSAIC_V_SHIFT;
    int lo_to = to & TRANSITION_MOSAIC_H_MASK;
    int hi_to = (to & TRANSITION_MOSAIC_V_MASK) >> TRANSITION_MOSAIC_V_SHIFT;
    int lo, hi;

    if (t >= FX32_CONST(1.0)) {
        lo = lo_to;
    } else if (t <= 0) {
        lo = lo_from;
    } else {
        lo = (int)((((s64)(FX32_CONST(1.0) - t) * (lo_from << 12) + (s64)t * (lo_to << 12)) >> 12)) >> 12;
    }

    if (t >= FX32_CONST(1.0)) {
        hi = hi_to;
    } else if (t <= 0) {
        hi = hi_from;
    } else {
        hi = (int)((((s64)(FX32_CONST(1.0) - t) * (hi_from << 12) + (s64)t * (hi_to << 12)) >> 12)) >> 12;
    }

    if (screens & TRANSITION_SCREEN_MAIN) {
        REG_MOSAIC;
        if ((flags & GX_WND_PLANEMASK_BG0) || (flags & GX_WND_PLANEMASK_BG1) || (flags & GX_WND_PLANEMASK_BG2)
            || (flags & GX_WND_PLANEMASK_BG3))
            REG_MOSAIC_BG = (unsigned char)(lo | (hi << TRANSITION_MOSAIC_V_SHIFT));
        if (flags & GX_WND_PLANEMASK_OBJ)
            REG_MOSAIC_OBJ = (unsigned char)(lo | (hi << TRANSITION_MOSAIC_V_SHIFT));
    }

    if (!(screens & TRANSITION_SCREEN_SUB))
        return;

    if (flags & GX_WND_PLANEMASK_OBJ)
        REG_DB_MOSAIC_OBJ = (unsigned char)(lo | (hi << TRANSITION_MOSAIC_V_SHIFT));

    if ((flags & GX_WND_PLANEMASK_BG0) || (flags & GX_WND_PLANEMASK_BG1) || (flags & GX_WND_PLANEMASK_BG2)
        || (flags & GX_WND_PLANEMASK_BG3))
        REG_DB_MOSAIC_BG = (unsigned char)(lo | (hi << TRANSITION_MOSAIC_V_SHIFT));
}

void Ov007Transition::apply_alpha(int t)
{
    unsigned char c1 = fx.alpha.eva_to;
    unsigned char c0 = fx.alpha.eva_from;
    int v2 = c1;
    if (t < FX32_CONST(1.0)) {
        if (t <= 0)
            v2 = c0;
        else
            v2 = (int)(((s64)(FX32_CONST(1.0) - t) * (c0 << 12) + (s64)t * (c1 << 12)) >> 12) >> 12;
    }
    {
        unsigned char d1 = fx.alpha.evb_to;
        unsigned char d0 = fx.alpha.evb_from;
        int vip = d1;
        if (t < FX32_CONST(1.0)) {
            if (t <= 0)
                vip = d0;
            else
                vip = (int)(((s64)(FX32_CONST(1.0) - t) * (d0 << 12) + (s64)t * (d1 << 12)) >> 12) >> 12;
        }
        if (effect == TRANSITION_EFFECT_CROSSFADE)
            vip = TRANSITION_ALPHA_FULL - v2;
        if (screens & TRANSITION_SCREEN_MAIN)
            REG_BLDALPHA = (u16)(v2 | (vip << 8));
        if (screens & TRANSITION_SCREEN_SUB)
            REG_DB_BLDALPHA = (u16)(v2 | (vip << 8));
    }
}

void Ov007Transition::apply_brightness(int t)
{
    int brightness = fx.brightness.to;
    int from = fx.brightness.from;

    if (t < FX32_CONST(1.0)) {
        if (t <= 0) {
            brightness = from;
        } else {
            brightness
                    = (int)(((s64)(FX32_CONST(1.0) - t) * (from << 12) + (s64)t * (brightness << 12)) >> 12)
                    >> 12;
        }
    }
    if (screens & TRANSITION_SCREEN_MAIN)
        G2_ChangeBlendBrightness(brightness);
    if (screens & TRANSITION_SCREEN_SUB)
        G2S_ChangeBlendBrightness(brightness);
}

Ov007Transition* Ov007Transition::create(void)
{
    Ov007Transition* tr = (Ov007Transition*)menu_mem_alloc(0, sizeof(Ov007Transition));
    tr->clear();
    return tr;
}

void transition_destroy(void* p)
{
    menu_mem_free(p);
}

void Ov007Transition::clear()
{
    screens = 0;
    effect = TRANSITION_EFFECT_NONE;
    state = TRANSITION_IDLE;
    end_action = TRANSITION_END_STOP;
    curve = TRANSITION_CURVE_LINEAR;
    t = 0;
    step = 0;
    reversed = 0;
    on_end = 0;
    request = 0;
    fx.brightness.to = 0;
    fx.brightness.from = fx.brightness.to;
    planes = fx.brightness.from;
}

void Ov007Transition::finish()
{
    state = TRANSITION_IDLE;
    t = FX32_CONST(1.0);
    request = 0;
    switch (effect) {
        case TRANSITION_EFFECT_MOSAIC:
            if (screens & TRANSITION_SCREEN_MAIN) {
                G2_BG0Mosaic(0);
                G2_BG1Mosaic(0);
                G2_BG2Mosaic(0);
                G2_BG3Mosaic(0);
            }
            if (screens & TRANSITION_SCREEN_SUB) {
                G2S_BG0Mosaic(0);
                G2S_BG1Mosaic(0);
                G2S_BG2Mosaic(0);
                G2S_BG3Mosaic(0);
            }
            break;
        case TRANSITION_EFFECT_ALPHA:
        case TRANSITION_EFFECT_CROSSFADE:
        case TRANSITION_EFFECT_BRIGHTNESS:
            if (screens & TRANSITION_SCREEN_MAIN) {
                G2_BlendNone();
            }
            if (screens & TRANSITION_SCREEN_SUB) {
                G2S_BlendNone();
            }
            break;
    }
}

void Ov007Transition::stop()
{
    finish();
}

void Ov007Transition::Begin()
{
    state = TRANSITION_RUNNING;
    t = 0;
    request = 0;

    switch (effect) {
        case TRANSITION_EFFECT_NONE:
            break;

        case TRANSITION_EFFECT_MOSAIC: {
            s32 mask = planes;
            if (screens & TRANSITION_SCREEN_MAIN) {
                if (mask & GX_WND_PLANEMASK_BG0)
                    REG_BG0CNT |= BG_CONTROL_MOSAIC;
                else
                    REG_BG0CNT &= ~BG_CONTROL_MOSAIC;
                if (mask & GX_WND_PLANEMASK_BG1)
                    REG_BG1CNT |= BG_CONTROL_MOSAIC;
                else
                    REG_BG1CNT &= ~BG_CONTROL_MOSAIC;
                if (mask & GX_WND_PLANEMASK_BG2)
                    REG_BG2CNT |= BG_CONTROL_MOSAIC;
                else
                    REG_BG2CNT &= ~BG_CONTROL_MOSAIC;
                if (mask & GX_WND_PLANEMASK_BG3)
                    REG_BG3CNT |= BG_CONTROL_MOSAIC;
                else
                    REG_BG3CNT &= ~BG_CONTROL_MOSAIC;
            }
            if (!(screens & TRANSITION_SCREEN_SUB))
                return;
            if (mask & GX_WND_PLANEMASK_BG0)
                REG_DB_BG0CNT |= BG_CONTROL_MOSAIC;
            else
                REG_DB_BG0CNT &= ~BG_CONTROL_MOSAIC;
            if (mask & GX_WND_PLANEMASK_BG1)
                REG_DB_BG1CNT |= BG_CONTROL_MOSAIC;
            else
                REG_DB_BG1CNT &= ~BG_CONTROL_MOSAIC;
            if (mask & GX_WND_PLANEMASK_BG2)
                REG_DB_BG2CNT |= BG_CONTROL_MOSAIC;
            else
                REG_DB_BG2CNT &= ~BG_CONTROL_MOSAIC;
            if (mask & GX_WND_PLANEMASK_BG3)
                REG_DB_BG3CNT |= BG_CONTROL_MOSAIC;
            else
                REG_DB_BG3CNT &= ~BG_CONTROL_MOSAIC;
            return;
        }

        case TRANSITION_EFFECT_ALPHA:
        case TRANSITION_EFFECT_CROSSFADE:
            if (screens & TRANSITION_SCREEN_MAIN) {
                G2_SetBlendAlpha(
                        planes,
                        fx.alpha.planes2,
                        reversed ? fx.alpha.eva_to : fx.alpha.eva_from,
                        reversed ? fx.alpha.evb_to : fx.alpha.evb_from
                );
            }
            if (!(screens & TRANSITION_SCREEN_SUB))
                return;
            G2S_SetBlendAlpha(
                    planes,
                    fx.alpha.planes2,
                    reversed ? fx.alpha.eva_to : fx.alpha.eva_from,
                    reversed ? fx.alpha.evb_to : fx.alpha.evb_from
            );
            return;

        case TRANSITION_EFFECT_BRIGHTNESS:
            if (screens & TRANSITION_SCREEN_MAIN) {
                G2_SetBlendBrightness(planes, reversed ? fx.brightness.to : fx.brightness.from);
            }
            if (!(screens & TRANSITION_SCREEN_SUB))
                return;
            G2S_SetBlendBrightness(planes, reversed ? fx.brightness.to : fx.brightness.from);
            return;
    }
}

void Ov007Transition::start_forward(int v)
{
    reversed = 0;
    screens = v;
    t = 0;
    Begin();
}

void Ov007Transition::start_backward(int v)
{
    reversed = 1;
    screens = v;
    t = 0;
    Begin();
}

void Ov007Transition::Update()
{
    int eased = 0;
    void (*on_end)(void);

    if (request == TRANSITION_REQUEST_START) {
        Begin();
    } else if (request == TRANSITION_REQUEST_STOP) {
        finish();
    }

    if (state == TRANSITION_IDLE)
        return;

    if (state == TRANSITION_RUNNING) {
        int* progress = &t;
        *progress += step;
        if (t > FX32_CONST(1.0)) {
            t = FX32_CONST(1.0);
            switch (end_action) {
                case TRANSITION_END_STOP:
                    stop();
                    break;
                case TRANSITION_END_HOLD:
                    state = TRANSITION_HELD;
                    break;
                case TRANSITION_END_LOOP:
                    if (reversed == 1)
                        start_backward(screens);
                    else
                        start_forward(screens);
                    break;
                case TRANSITION_END_PING_PONG:
                    if (reversed == 1)
                        start_forward(screens);
                    else
                        start_backward(screens);
                    break;
            }

            on_end = this->on_end;
            if (on_end != 0) {
                on_end();
            }
            if (on_end == this->on_end && (u32)end_action <= 1)
                this->on_end = 0;
        }
    }

    if (state == TRANSITION_IDLE)
        return;

    switch (curve) {
        case TRANSITION_CURVE_LINEAR:
            eased = t;
            break;
        case TRANSITION_CURVE_OUT_AND_BACK:
            eased = t << 1;
            if (eased > FX32_CONST(1.0))
                eased = -(eased - FX32_CONST(2.0));
            break;
        case TRANSITION_CURVE_SQUARED:
            eased = (int)(((long long)t * t) >> 12);
            break;
        case TRANSITION_CURVE_NONE:
            break;
    }

    if (reversed == 1)
        eased = FX32_CONST(1.0) - eased;

    switch (effect) {
        case TRANSITION_EFFECT_MOSAIC:
            apply_mosaic(eased);
            break;
        case TRANSITION_EFFECT_ALPHA:
        case TRANSITION_EFFECT_CROSSFADE:
            apply_alpha(eased);
            break;
        case TRANSITION_EFFECT_BRIGHTNESS:
            apply_brightness(eased);
            break;
        default:
            break;
    }
}
