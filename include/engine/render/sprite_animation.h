#ifndef OAMANIMATION_H
#define OAMANIMATION_H

#include "base_types.h"

typedef struct SpriteAnimFrame {
    s32 tile;
    s32 duration;
} SpriteAnimFrame;

struct SpriteAnimation {
    const SpriteAnimFrame* frames;
    s32 tile;
    s32 scale_x;
    s32 scale_y;
    s32 frameCount;
    s32 frame;
    s32 frame_duration;
    s32 elapsed;
    s16 rotation;
    s8 palette;
    s8 priority;
    u8 loops;
    u8 enabled;
    u8 affine;
    u8 pad_027;

    s32 screen;

#ifdef __cplusplus
    SpriteAnimation();
    ~SpriteAnimation();

    void init(int* src, int screen, int loops, u8 enabled, u8 affine);
#endif
};

typedef char OamAnimFrameSizeMustBe8[sizeof(SpriteAnimFrame) == 8 ? 1 : -1];
typedef char OamAnimationSizeMustBe0x2c[sizeof(struct SpriteAnimation) == 0x2c ? 1 : -1];

#ifdef __cplusplus
extern "C" {
#endif

int oam_animation_set_frame(struct SpriteAnimation*, int);
int oam_animation_restart(struct SpriteAnimation*);
void oam_animation_update(struct SpriteAnimation*);

#ifdef __cplusplus
}
#endif
#endif
