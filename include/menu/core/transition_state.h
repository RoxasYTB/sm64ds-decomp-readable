#ifndef OV007_TRANSITION_H
#define OV007_TRANSITION_H

#include "base_types.h"

typedef struct Ov007Transition {
    s32 effect;
    u32 screens;
    s32 state;
    s32 end_action;       
    s32 curve;
    s32 t;
    s32 step;
    s32 reversed;
    s32 request;
    void (*on_end)(void);

    s32 planes;
    union {
        struct {
            s32 from;
            s32 to;
        } brightness;
        struct {
            u8 from;
            u8 to;
        } mosaic;
        struct {
            s32 planes2;
            u8 eva_from;
            u8 evb_from;
            u8 eva_to;
            u8 evb_to;
        } alpha;
    } fx;
#ifdef __cplusplus
    void apply_alpha(int t);
    void apply_brightness(int t);
    void apply_mosaic(int t);
    void Begin();
    void clear();
    static Ov007Transition *create(void);
    void finish();
    void start_backward(int v);
    void start_forward(int v);
    void Stop();
    void Update();
#endif
} Ov007Transition;

#define TRANSITION_EFFECT_NONE       0
#define TRANSITION_EFFECT_MOSAIC     1
#define TRANSITION_EFFECT_ALPHA      2
#define TRANSITION_EFFECT_CROSSFADE  3
#define TRANSITION_EFFECT_BRIGHTNESS 4

#define TRANSITION_IDLE    0
#define TRANSITION_RUNNING 1
#define TRANSITION_HELD    3

#define TRANSITION_END_STOP      0
#define TRANSITION_END_HOLD      1
#define TRANSITION_END_LOOP      2
#define TRANSITION_END_PING_PONG 3

#define TRANSITION_CURVE_LINEAR       0
#define TRANSITION_CURVE_OUT_AND_BACK 1
#define TRANSITION_CURVE_SQUARED      2
#define TRANSITION_CURVE_NONE         3

#define TRANSITION_REQUEST_START 1
#define TRANSITION_REQUEST_STOP  2

#define TRANSITION_BRIGHTNESS_FULL 16
#define TRANSITION_ALPHA_FULL      16
#define TRANSITION_PLANES_ALL    0x3f
#define TRANSITION_PLANES_NO_OBJ 0x2f
#define TRANSITION_PLANES_NO_BG1 0x3d

#define TRANSITION_SCREEN_MAIN 1
#define TRANSITION_SCREEN_SUB  2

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

typedef char Ov007TransitionSizeMustBe0x34[sizeof(Ov007Transition) == 0x34 ? 1 : -1];

#endif
