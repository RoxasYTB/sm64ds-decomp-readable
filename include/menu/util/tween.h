#ifndef OV007_TWEEN_H
#define OV007_TWEEN_H

#include "base_types.h"
#include "nitro/fx/fx_types.h"

enum TweenState {
    TWEEN_IDLE = 0,
    TWEEN_RUNNING = 1,
    TWEEN_ARRIVED = 2,
    TWEEN_DONE = 3
};

enum TweenMode {
    TWEEN_BLEND = 0,
    TWEEN_STEP = 1
};

typedef struct Ov007Tween {
    s32 state;
    s32 mode;
    s32 step;
    s16 t;
    s32 *out;
    s32 from;
    s32 to;
} Ov007Tween;

typedef char Ov007Tween_size_must_be_0x1c[sizeof(Ov007Tween) == 0x1c ? 1 : -1];

typedef struct Ov007VecTween {
    s32 state;
    s32 mode;
    s32 step;
    s16 t;
    VecFx32 *out;
    VecFx32 from;
    VecFx32 to;
} Ov007VecTween;

typedef char Ov007VecTween_size_must_be_0x2c[sizeof(Ov007VecTween) == 0x2c ? 1 : -1];

#endif
