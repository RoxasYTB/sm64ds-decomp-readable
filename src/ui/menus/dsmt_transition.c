/* dsmt_transition -- ov007 unit: 12 functions, .text only.
 *
 * The title menu's screen-transition engine. A transition record is created
 * empty, configured by its callers, started forwards or backwards, advanced
 * one frame at a time, and finally freed; the unnamed helpers are its start,
 * stop, clear and per-effect appliers. VecTween_Update begins the vector
 * tween unit and is the end edge.
 *
 * Emission order: mwccarm 2004/b56 emits one .text section per function in
 * the reverse of source order, so the highest-address function is written
 * first here and the functions come out in ROM order.
 */
#include "types.h"
#include "units.h"
#include "Ov007Transition.h"
#include "Ov007MenuMem.h"
#include "nitro/gx/g2.h"
#include "nitro/gx/gx_bgcnt.h"
#include "nitro/hw/registers.h"

/* A BG mosaic size byte: horizontal size in the low nibble, vertical in the high one. */
#define TRANSITION_MOSAIC_H_MASK  0x0f
#define TRANSITION_MOSAIC_V_MASK  0xf0
#define TRANSITION_MOSAIC_V_SHIFT 4
/* tr->planes and the masks below: bit n is BGn and bit 4 the OBJ layer (the GX_WND_PLANEMASK bits). */

void Transition_Begin(Ov007Transition *tr);
void Transition_Finish(Ov007Transition *tr);
void Transition_Stop(Ov007Transition *tr);
void Transition_Clear(Ov007Transition *tr);
void Transition_ApplyBrightness(Ov007Transition *tr, int t);
void Transition_ApplyAlpha(Ov007Transition *tr, int t);
void Transition_ApplyMosaic(Ov007Transition *tr, int t);

/* Blends the BG mosaic sizes from..to at t on the transition's screens. */
// @symbol Transition_ApplyMosaic
void Transition_ApplyMosaic(Ov007Transition *tr, int t) {
    unsigned char from = tr->fx.mosaic.from;
    unsigned char to = tr->fx.mosaic.to;
    int loFrom = from & TRANSITION_MOSAIC_H_MASK;
    unsigned int flags = tr->planes;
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

    if (tr->screens & TRANSITION_SCREEN_MAIN) {
        REG_MOSAIC; /* read and dropped, as the ROM does */
        if ((flags & GX_WND_PLANEMASK_BG0) || (flags & GX_WND_PLANEMASK_BG1) ||
            (flags & GX_WND_PLANEMASK_BG2) || (flags & GX_WND_PLANEMASK_BG3))
            REG_MOSAIC_BG = (unsigned char)(lo | (hi << TRANSITION_MOSAIC_V_SHIFT));
        if (flags & GX_WND_PLANEMASK_OBJ)
            REG_MOSAIC_OBJ = (unsigned char)(lo | (hi << TRANSITION_MOSAIC_V_SHIFT));
    }

    if (!(tr->screens & TRANSITION_SCREEN_SUB))
        return;

    if (flags & GX_WND_PLANEMASK_OBJ)
        REG_DB_MOSAIC_OBJ = (unsigned char)(lo | (hi << TRANSITION_MOSAIC_V_SHIFT));

    if ((flags & GX_WND_PLANEMASK_BG0) || (flags & GX_WND_PLANEMASK_BG1) ||
            (flags & GX_WND_PLANEMASK_BG2) || (flags & GX_WND_PLANEMASK_BG3))
        REG_DB_MOSAIC_BG = (unsigned char)(lo | (hi << TRANSITION_MOSAIC_V_SHIFT));
}

/* Blends BLDALPHA's eva/evb from..to at t on the transition's screens. */
// @symbol Transition_ApplyAlpha
void Transition_ApplyAlpha(Ov007Transition *tr, int t) {
    unsigned char c1 = tr->fx.alpha.evaTo;
    unsigned char c0 = tr->fx.alpha.evaFrom;
    int v2 = c1;
    if (t < FX32_CONST(1.0)) {
        if (t <= 0)
            v2 = c0;
        else
            v2 = (int)(((s64)(FX32_CONST(1.0) - t) * (c0 << 12) + (s64)t * (c1 << 12)) >> 12) >> 12;
    }
    {
        unsigned char d1 = tr->fx.alpha.evbTo;
        unsigned char d0 = tr->fx.alpha.evbFrom;
        int vip = d1;
        if (t < FX32_CONST(1.0)) {
            if (t <= 0)
                vip = d0;
            else
                vip = (int)(((s64)(FX32_CONST(1.0) - t) * (d0 << 12) + (s64)t * (d1 << 12)) >> 12) >> 12;
        }
        if (tr->effect == TRANSITION_EFFECT_CROSSFADE)
            vip = TRANSITION_ALPHA_FULL - v2;
        if (tr->screens & TRANSITION_SCREEN_MAIN)
            REG_BLDALPHA = (u16)(v2 | (vip << 8));
        if (tr->screens & TRANSITION_SCREEN_SUB)
            REG_DB_BLDALPHA = (u16)(v2 | (vip << 8));
    }
}

/* Blends master brightness from..to at t on the transition's screens. */
// @symbol Transition_ApplyBrightness
void Transition_ApplyBrightness(Ov007Transition *tr, int t) {
    int brightness = tr->fx.brightness.to;
    int from = tr->fx.brightness.from;

    if (t < FX32_CONST(1.0)) {
        if (t <= 0) {
            brightness = from;
        } else {
            brightness =
                (int)(((s64)(FX32_CONST(1.0) - t) * (from << 12) + (s64)t * (brightness << 12)) >> 12) >> 12;
        }
    }
    if (tr->screens & TRANSITION_SCREEN_MAIN)
        G2_ChangeBlendBrightness(brightness);
    if (tr->screens & TRANSITION_SCREEN_SUB)
        G2S_ChangeBlendBrightness(brightness);
}

// @symbol Transition_Create
Ov007Transition *Transition_Create(void) {
    Ov007Transition *tr = MenuMem_Alloc(0, sizeof(Ov007Transition));
    Transition_Clear(tr);
    return tr;
}

// @symbol Transition_Destroy
void Transition_Destroy(void *p) {
    MenuMem_Free(p);
}

/* Clears a transition record. */
// @symbol Transition_Clear
void Transition_Clear(Ov007Transition *tr) {
    tr->screens = 0;
    tr->effect = TRANSITION_EFFECT_NONE;
    tr->state = TRANSITION_IDLE;
    tr->endAction = TRANSITION_END_STOP;
    tr->curve = TRANSITION_CURVE_LINEAR;
    tr->t = 0;
    tr->step = 0;
    tr->reversed = 0;
    tr->onEnd = 0;
    tr->request = 0;
    tr->fx.brightness.to = 0;
    tr->fx.brightness.from = tr->fx.brightness.to;
    tr->planes = tr->fx.brightness.from;
}

/* Ends the transition (state 0, t = FX32_CONST(1.0)) and turns its mosaic or blending off. */
// @symbol Transition_Finish
void Transition_Finish(Ov007Transition *tr) {
    tr->state = TRANSITION_IDLE;
    tr->t = FX32_CONST(1.0);
    tr->request = 0;
    switch (tr->effect) {
    case TRANSITION_EFFECT_MOSAIC:
        if (tr->screens & TRANSITION_SCREEN_MAIN) {
            G2_BG0Mosaic(0);
            G2_BG1Mosaic(0);
            G2_BG2Mosaic(0);
            G2_BG3Mosaic(0);
        }
        if (tr->screens & TRANSITION_SCREEN_SUB) {
            G2S_BG0Mosaic(0);
            G2S_BG1Mosaic(0);
            G2S_BG2Mosaic(0);
            G2S_BG3Mosaic(0);
        }
        break;
    case TRANSITION_EFFECT_ALPHA:
    case TRANSITION_EFFECT_CROSSFADE:
    case TRANSITION_EFFECT_BRIGHTNESS:
        if (tr->screens & TRANSITION_SCREEN_MAIN) {
            G2_BlendNone();
        }
        if (tr->screens & TRANSITION_SCREEN_SUB) {
            G2S_BlendNone();
        }
        break;
    }
}

/* Same as Transition_Finish. */
// @symbol Transition_Stop
void Transition_Stop(Ov007Transition *tr) {
    Transition_Finish(tr);
}

/* Starts the transition (state 1, t = 0) and writes its effect's starting registers. */
// @symbol Transition_Begin
void Transition_Begin(Ov007Transition *tr) {
    tr->state = TRANSITION_RUNNING;
    tr->t = 0;
    tr->request = 0;

    switch (tr->effect) {
    case TRANSITION_EFFECT_NONE:
        break;

    case TRANSITION_EFFECT_MOSAIC: {
        s32 mask = tr->planes;
        if (tr->screens & TRANSITION_SCREEN_MAIN) {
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
        if (!(tr->screens & TRANSITION_SCREEN_SUB))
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
        if (tr->screens & TRANSITION_SCREEN_MAIN) {
            G2_SetBlendAlpha(tr->planes, tr->fx.alpha.planes2,
                             tr->reversed ? tr->fx.alpha.evaTo : tr->fx.alpha.evaFrom,
                             tr->reversed ? tr->fx.alpha.evbTo : tr->fx.alpha.evbFrom);
        }
        if (!(tr->screens & TRANSITION_SCREEN_SUB))
            return;
        G2S_SetBlendAlpha(tr->planes, tr->fx.alpha.planes2,
                          tr->reversed ? tr->fx.alpha.evaTo : tr->fx.alpha.evaFrom,
                          tr->reversed ? tr->fx.alpha.evbTo : tr->fx.alpha.evbFrom);
        return;

    case TRANSITION_EFFECT_BRIGHTNESS:
        if (tr->screens & TRANSITION_SCREEN_MAIN) {
            G2_SetBlendBrightness(tr->planes,
                                  tr->reversed ? tr->fx.brightness.to : tr->fx.brightness.from);
        }
        if (!(tr->screens & TRANSITION_SCREEN_SUB))
            return;
        G2S_SetBlendBrightness(tr->planes,
                               tr->reversed ? tr->fx.brightness.to : tr->fx.brightness.from);
        return;
    }
}

// @symbol Transition_StartForward
void Transition_StartForward(Ov007Transition *tr, int v) {
    tr->reversed = 0;
    tr->screens = v;
    tr->t = 0;
    Transition_Begin(tr);
}

// @symbol Transition_StartBackward
void Transition_StartBackward(Ov007Transition *tr, int v) {
    tr->reversed = 1;
    tr->screens = v;
    tr->t = 0;
    Transition_Begin(tr);
}

// @symbol Transition_Update
void Transition_Update(Ov007Transition *tr) {
    int eased = 0;
    void (*onEnd)(void);

    if (tr->request == TRANSITION_REQUEST_START) {
        Transition_Begin(tr);
    } else if (tr->request == TRANSITION_REQUEST_STOP) {
        Transition_Finish(tr);
    }

    if (tr->state == TRANSITION_IDLE)
        return;

    if (tr->state == TRANSITION_RUNNING) {
        int *progress = &tr->t;
        *progress += tr->step;
        if (tr->t > FX32_CONST(1.0)) {
            tr->t = FX32_CONST(1.0);
            switch (tr->endAction) {
            case TRANSITION_END_STOP:
                Transition_Stop(tr);
                break;
            case TRANSITION_END_HOLD:
                tr->state = TRANSITION_HELD;
                break;
            case TRANSITION_END_LOOP:
                if (tr->reversed == 1)
                    Transition_StartBackward(tr, tr->screens);
                else
                    Transition_StartForward(tr, tr->screens);
                break;
            case TRANSITION_END_PING_PONG:
                if (tr->reversed == 1)
                    Transition_StartForward(tr, tr->screens);
                else
                    Transition_StartBackward(tr, tr->screens);
                break;
            }

            onEnd = tr->onEnd;
            if (onEnd != 0) {
                onEnd();
            }
            if (onEnd == tr->onEnd && (u32)tr->endAction <= 1)
                tr->onEnd = 0;
        }
    }

    if (tr->state == TRANSITION_IDLE)
        return;

    switch (tr->curve) {
    case TRANSITION_CURVE_LINEAR:
        eased = tr->t;
        break;
    case TRANSITION_CURVE_OUT_AND_BACK:
        eased = tr->t << 1;
        if (eased > FX32_CONST(1.0))
            eased = -(eased - FX32_CONST(2.0));
        break;
    case TRANSITION_CURVE_SQUARED:
        eased = (int)(((long long)tr->t * tr->t) >> 12);
        break;
    case TRANSITION_CURVE_NONE:
        break;
    }

    if (tr->reversed == 1)
        eased = FX32_CONST(1.0) - eased;

    switch (tr->effect) {
    case TRANSITION_EFFECT_MOSAIC:
        Transition_ApplyMosaic(tr, eased);
        break;
    case TRANSITION_EFFECT_ALPHA:
    case TRANSITION_EFFECT_CROSSFADE:
        Transition_ApplyAlpha(tr, eased);
        break;
    case TRANSITION_EFFECT_BRIGHTNESS:
        Transition_ApplyBrightness(tr, eased);
        break;
    default:
        break;
    }
}
