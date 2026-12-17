#ifndef OV007_TWEEN_H
#define OV007_TWEEN_H

#include "types.h"
#include "nitro/fx/fx.h"

/* Reconstructed layout and name, not recovered class identity. A scalar tween
 * that drives one s32 through `out`: Tween_Create allocates the 0x1c
 * bytes and binds `out`, Tween_Reset clears the first four fields, and
 * Tween_Update updates it once per frame. The 0x2c-byte vector tween
 * that VecTween_Create allocates (updated by VecTween_Update) shares
 * this prefix through Tween_Reset and Tween_StepBlend. */
/* A tween's state: callers set TWEEN_RUNNING to start it; it becomes
 * TWEEN_ARRIVED on the frame it reaches its target and TWEEN_DONE (the update
 * then returns 1) on the next one. */
enum TweenState {
    TWEEN_IDLE = 0,
    TWEEN_RUNNING = 1,
    TWEEN_ARRIVED = 2,
    TWEEN_DONE = 3
};

/* TWEEN_BLEND mixes from and to by the fraction t; TWEEN_STEP moves the value
 * toward `to` by at most `step` a frame. */
enum TweenMode {
    TWEEN_BLEND = 0,
    TWEEN_STEP = 1
};

typedef struct Ov007Tween {
    s32 state; /* 0x00 -- a TweenState; Tween_Reset sets it idle */
    s32 mode;  /* 0x04 -- a TweenMode */
    s32 step;  /* 0x08 -- blend: Tween_StepBlend adds it to t; step: the largest move */
    s16 t;     /* 0x0c -- blend fraction, 0..1.0; Tween_StepBlend stops it at 1.0 */
    s32 *out;  /* 0x10 -- Tween_Create binds it; Tween_Update writes the value through it */
    s32 from;  /* 0x14 -- mode 0 start value; callers also seed *out with it */
    s32 to;    /* 0x18 -- target: mode 0 end value, mode 1 destination */
} Ov007Tween;

typedef char Ov007Tween_size_must_be_0x1c[sizeof(Ov007Tween) == 0x1c ? 1 : -1];

/* The 0x2c-byte vector tween VecTween_Create allocates and
 * VecTween_Update updates: Ov007Tween's first five fields, then the
 * from/to vectors in place of the scalars. Mode 0 blends each component from
 * `from` to `to` by t; mode 1 moves *out toward `to` by at most `step`.
 * The vectors are the SDK's VecFx32: on arrival VecTween_Update copies
 * `to` into *out as one ldm/stm block, a C struct copy, where the game's
 * Vector3 always copies word by word. */
typedef struct Ov007VecTween {
    s32 state;    /* 0x00 */
    s32 mode;     /* 0x04 */
    s32 step;     /* 0x08: blend: Tween_StepBlend adds it to t; step: the largest move */
    s16 t;        /* 0x0c */
    VecFx32 *out; /* 0x10: VecTween_Create binds it */
    VecFx32 from; /* 0x14 */
    VecFx32 to;   /* 0x20 */
} Ov007VecTween;

typedef char Ov007VecTween_size_must_be_0x2c[sizeof(Ov007VecTween) == 0x2c ? 1 : -1];

#endif
