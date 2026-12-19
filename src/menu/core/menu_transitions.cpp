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

void Ov007Transition::ApplyMosaic(int t) {
    unsigned char from = fx.mosaic.from;
    unsigned char to = fx.mosaic.to;
    int loFrom = from & TRANSITION_MOSAIC_H_MASK;
    unsigned int flags = planes;
    int hiFrom = (from & TRANSITION_MOSAIC_V_MASK) >> TRANSITION_MOSAIC_V_SHIFT;
    int loTo = to & TRANSITION_MOSAIC_H_MASK;
    int hiTo = (to & TRANSITION_MOSAIC_V_MASK) >> TRANSITION_MOSAIC_V_SHIFT;
    int lo, hi;

    if (t >= FX32_CONST(1.0)) {
        lo = loTo;
    } else if (t <= 0) {
        lo = loFrom;
    } else {
        lo = (int)((((s64)(FX32_CONST(1.0) - t) * (loFrom << 12) + (s64)t * (loTo << 12)) >> 12)) >> 12;
    }

    if (t >= FX32_CONST(1.0)) {
        hi = hiTo;
    } else if (t <= 0) {
        hi = hiFrom;
    } else {
        hi = (int)((((s64)(FX32_CONST(1.0) - t) * (hiFrom << 12) + (s64)t * (hiTo << 12)) >> 12)) >> 12;
    }

    if (screens & TRANSITION_SCREEN_MAIN) {
        REG_MOSAIC;
        if ((flags & GX_WND_PLANEMASK_BG0) || (flags & GX_WND_PLANEMASK_BG1) ||
            (flags & GX_WND_PLANEMASK_BG2) || (flags & GX_WND_PLANEMASK_BG3))
            REG_MOSAIC_BG = (unsigned char)(lo | (hi << TRANSITION_MOSAIC_V_SHIFT));
        if (flags & GX_WND_PLANEMASK_OBJ)
            REG_MOSAIC_OBJ = (unsigned char)(lo | (hi << TRANSITION_MOSAIC_V_SHIFT));
    }

    if (!(screens & TRANSITION_SCREEN_SUB))
        return;

    if (flags & GX_WND_PLANEMASK_OBJ)
        REG_DB_MOSAIC_OBJ = (unsigned char)(lo | (hi << TRANSITION_MOSAIC_V_SHIFT));

    if ((flags & GX_WND_PLANEMASK_BG0) || (flags & GX_WND_PLANEMASK_BG1) ||
            (flags & GX_WND_PLANEMASK_BG2) || (flags & GX_WND_PLANEMASK_BG3))
        REG_DB_MOSAIC_BG = (unsigned char)(lo | (hi << TRANSITION_MOSAIC_V_SHIFT));
}

void Ov007Transition::ApplyAlpha(int t) {
    unsigned char c1 = fx.alpha.evaTo;
    unsigned char c0 = fx.alpha.evaFrom;
    int v2 = c1;
    if (t < FX32_CONST(1.0)) {
        if (t <= 0)
            v2 = c0;
        else
            v2 = (int)(((s64)(FX32_CONST(1.0) - t) * (c0 << 12) + (s64)t * (c1 << 12)) >> 12) >> 12;
    }
    {
        unsigned char d1 = fx.alpha.evbTo;
        unsigned char d0 = fx.alpha.evbFrom;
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

void Ov007Transition::ApplyBrightness(int t) {
    int brightness = fx.brightness.to;
    int from = fx.brightness.from;

    if (t < FX32_CONST(1.0)) {
        if (t <= 0) {
            brightness = from;
        } else {
            brightness =
                (int)(((s64)(FX32_CONST(1.0) - t) * (from << 12) + (s64)t * (brightness << 12)) >> 12) >> 12;
        }
    }
    if (screens & TRANSITION_SCREEN_MAIN)
        G2_ChangeBlendBrightness(brightness);
    if (screens & TRANSITION_SCREEN_SUB)
        G2S_ChangeBlendBrightness(brightness);
}

Ov007Transition *Ov007Transition::Create(void) {
    Ov007Transition *tr = (Ov007Transition *)MenuMem_Alloc(0, sizeof(Ov007Transition));
    tr->Clear();
    return tr;
}

void Transition_Destroy(void *p) {
    MenuMem_Free(p);
}

void Ov007Transition::Clear() {
    screens = 0;
    effect = TRANSITION_EFFECT_NONE;
    state = TRANSITION_IDLE;
    endAction = TRANSITION_END_STOP;
    curve = TRANSITION_CURVE_LINEAR;
    t = 0;
    step = 0;
    reversed = 0;
    onEnd = 0;
    request = 0;
    fx.brightness.to = 0;
    fx.brightness.from = fx.brightness.to;
    planes = fx.brightness.from;
}

void Ov007Transition::Finish() {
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

void Ov007Transition::Stop() {
    Finish();
}

void Ov007Transition::Begin() {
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
            G2_SetBlendAlpha(planes, fx.alpha.planes2,
                             reversed ? fx.alpha.evaTo : fx.alpha.evaFrom,
                             reversed ? fx.alpha.evbTo : fx.alpha.evbFrom);
        }
        if (!(screens & TRANSITION_SCREEN_SUB))
            return;
        G2S_SetBlendAlpha(planes, fx.alpha.planes2,
                          reversed ? fx.alpha.evaTo : fx.alpha.evaFrom,
                          reversed ? fx.alpha.evbTo : fx.alpha.evbFrom);
        return;

    case TRANSITION_EFFECT_BRIGHTNESS:
        if (screens & TRANSITION_SCREEN_MAIN) {
            G2_SetBlendBrightness(planes,
                                  reversed ? fx.brightness.to : fx.brightness.from);
        }
        if (!(screens & TRANSITION_SCREEN_SUB))
            return;
        G2S_SetBlendBrightness(planes,
                               reversed ? fx.brightness.to : fx.brightness.from);
        return;
    }
}

void Ov007Transition::StartForward(int v) {
    reversed = 0;
    screens = v;
    t = 0;
    Begin();
}

void Ov007Transition::StartBackward(int v) {
    reversed = 1;
    screens = v;
    t = 0;
    Begin();
}

void Ov007Transition::Update() {
    int eased = 0;
    void (*onEnd)(void);

    if (request == TRANSITION_REQUEST_START) {
        Begin();
    } else if (request == TRANSITION_REQUEST_STOP) {
        Finish();
    }

    if (state == TRANSITION_IDLE)
        return;

    if (state == TRANSITION_RUNNING) {
        int *progress = &t;
        *progress += step;
        if (t > FX32_CONST(1.0)) {
            t = FX32_CONST(1.0);
            switch (endAction) {
            case TRANSITION_END_STOP:
                Stop();
                break;
            case TRANSITION_END_HOLD:
                state = TRANSITION_HELD;
                break;
            case TRANSITION_END_LOOP:
                if (reversed == 1)
                    StartBackward(screens);
                else
                    StartForward(screens);
                break;
            case TRANSITION_END_PING_PONG:
                if (reversed == 1)
                    StartForward(screens);
                else
                    StartBackward(screens);
                break;
            }

            onEnd = this->onEnd;
            if (onEnd != 0) {
                onEnd();
            }
            if (onEnd == this->onEnd && (u32)endAction <= 1)
                this->onEnd = 0;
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
        ApplyMosaic(eased);
        break;
    case TRANSITION_EFFECT_ALPHA:
    case TRANSITION_EFFECT_CROSSFADE:
        ApplyAlpha(eased);
        break;
    case TRANSITION_EFFECT_BRIGHTNESS:
        ApplyBrightness(eased);
        break;
    default:
        break;
    }
}
