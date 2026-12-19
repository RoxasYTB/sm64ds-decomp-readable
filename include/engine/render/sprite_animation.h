#ifndef OAMANIMATION_H
#define OAMANIMATION_H

#include "base_types.h"

typedef struct OamAnimFrame {
    s32 tile;
    s32 duration;
} OamAnimFrame;

struct OamAnimation {
    const OamAnimFrame *frames;
    s32 tile;
    s32 scale_x;
    s32 scale_y;
    s32 frameCount;
    s32 frame;
    s32 frame_duration;
    s32 elapsed;
    s16 rotation;
    s8  palette;
    s8  priority;
    u8  loops;
    u8  enabled;
    u8  affine;
    u8  pad_027;

    s32 screen;

#ifdef __cplusplus
    OamAnimation();
    ~OamAnimation();

    void Init(int *src, int screen, int loops, u8 enabled, u8 affine);
#endif
};

typedef char OamAnimFrameSizeMustBe8[sizeof(OamAnimFrame) == 8 ? 1 : -1];
typedef char OamAnimationSizeMustBe0x2c[sizeof(struct OamAnimation) == 0x2c ? 1 : -1];

#ifdef __cplusplus
extern "C" {
#endif

int oam_animation_set_frame(struct OamAnimation *, int);
int oam_animation_restart(struct OamAnimation *);
void oam_animation_update(struct OamAnimation *);

#ifdef __cplusplus
}
#endif
#endif
