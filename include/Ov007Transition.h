#ifndef OV007_TRANSITION_H
#define OV007_TRANSITION_H

#include "types.h"

/* Reconstructed layout and name, not recovered class identity. The 0x34-byte
 * screen transition Transition_Create allocates and Transition_Clear
 * clears. Transition_Update runs it once a frame: it eases t along
 * `curve` and hands the eased value to the effect's applier, which writes
 * the 2D engines' registers for each screen in `screens`:
 *   1 mosaic          Transition_ApplyMosaic
 *   2/3 blend alpha   Transition_ApplyAlpha
 *   4 brightness      Transition_ApplyBrightness
 * Transition_Begin starts it (request 1) and Transition_Finish stops it
 * (request 2). Transition_StartBackward and Transition_StartForward restart it
 * backwards and forwards. */
typedef struct Ov007Transition {
    s32 effect;          /* 0x00: 1 mosaic, 2/3 blend alpha, 4 brightness */
    u32 screens;         /* 0x04: bit 0 main engine (0x0400xxxx), bit 1 sub (0x04001xxx) */
    s32 state;           /* 0x08: 0 idle (c897c), 1 running (c86c4), 3 held at the end */
    s32 endAction;       /* 0x0c: on reaching t = 0x1000: 0 stop, 1 hold,
                          * 2/3 restart forwards/backwards by `reversed` */
    s32 curve;           /* 0x10: 0 linear, 1 out-and-back, 2 squared, 3 none */
    s32 t;               /* 0x14: Q12 progress, clamped at 0x1000 */
    s32 step;            /* 0x18: added to t each frame */
    s32 reversed;        /* 0x1c: 1 runs the curve backwards (c8688 sets 1, c86a8 0) */
    s32 request;         /* 0x20: 1 start (c86c4), 2 stop (c897c); both clear it */
    void (*onEnd)(void); /* 0x24: called when t reaches the end */
    /* 0x28: the layers the effect applies to: c86c4's mosaic BG mask and
     * SetBlendAlpha/SetBlendBrightness planes, and c8c88's mask */
    s32 planes;
    union {
        struct {
            s32 from; /* 0x2c: c8b34 eases from this level */
            s32 to;   /* 0x30: to this one */
        } brightness;
        struct {
            u8 from; /* 0x2c: c8c88's mosaic sizes, 4 bits per axis */
            u8 to;   /* 0x2d */
        } mosaic;
        struct {
            s32 planes2; /* 0x2c: SetBlendAlpha's second-target planes (c86c4) */
            u8 evaFrom;  /* 0x30: c8bc8 eases EVA/EVB from/to */
            u8 evbFrom;  /* 0x31 */
            u8 evaTo;    /* 0x32 */
            u8 evbTo;    /* 0x33 */
        } alpha;
    } fx;
} Ov007Transition;

/* effect */
#define TRANSITION_EFFECT_NONE       0
#define TRANSITION_EFFECT_MOSAIC     1
#define TRANSITION_EFFECT_ALPHA      2
#define TRANSITION_EFFECT_CROSSFADE  3 /* alpha with EVB = 16 - EVA */
#define TRANSITION_EFFECT_BRIGHTNESS 4

/* state */
#define TRANSITION_IDLE    0
#define TRANSITION_RUNNING 1
#define TRANSITION_HELD    3

/* endAction */
#define TRANSITION_END_STOP      0
#define TRANSITION_END_HOLD      1
#define TRANSITION_END_LOOP      2 /* restart in the same direction */
#define TRANSITION_END_PING_PONG 3 /* restart in the other direction */

/* curve */
#define TRANSITION_CURVE_LINEAR       0
#define TRANSITION_CURVE_OUT_AND_BACK 1
#define TRANSITION_CURVE_SQUARED      2
#define TRANSITION_CURVE_NONE         3

/* request */
#define TRANSITION_REQUEST_START 1
#define TRANSITION_REQUEST_STOP  2

/* screens */
/* Blend registers: the brightness fades to 16 (white) or -16 (black), and the two alpha
 * coefficients of a crossfade add up to 16. */
#define TRANSITION_BRIGHTNESS_FULL 16
#define TRANSITION_ALPHA_FULL      16
/* BLDCNT plane masks (GX_WND_PLANEMASK bits). */
#define TRANSITION_PLANES_ALL    0x3f /* BG0-BG3, OBJ and the backdrop */
#define TRANSITION_PLANES_NO_OBJ 0x2f
#define TRANSITION_PLANES_NO_BG1 0x3d

#define TRANSITION_SCREEN_MAIN 1
#define TRANSITION_SCREEN_SUB  2

/* RequestScreenFade's kinds and flags (ScreenFade_Start sets each one up). */
#define SCREEN_FADE_FROM_WHITE        1
#define SCREEN_FADE_FROM_BLACK        2
#define SCREEN_FADE_FROM_BLACK_NO_OBJ 3
#define SCREEN_FADE_FROM_BLACK_SLOW   4
#define SCREEN_FADE_CLEAR             5
#define SCREEN_FADE_BLACK             6
#define SCREEN_FADE_BLACK_NO_OBJ      7
#define SCREEN_FADE_DIM               8
#define SCREEN_FADE_CROSSFADE         9
#define SCREEN_FADE_MODEL             0x01
#define SCREEN_FADE_FORWARD           0x02
#define SCREEN_FADE_MAIN_ONLY         0x04
#define SCREEN_FADE_SUB_ONLY          0x08
#define SCREEN_FADE_CLEAR_FIRST       0x10

typedef char Ov007Transition_size_must_be_0x34[sizeof(Ov007Transition) == 0x34 ? 1 : -1];

#endif
