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
    s32 scaleX;
    s32 scaleY;
    s32 frameCount;
    s32 frame;
    s32 frameDuration;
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

typedef char OamAnimFrame_size_must_be_8[sizeof(OamAnimFrame) == 8 ? 1 : -1];
typedef char OamAnimation_size_must_be_0x2c[sizeof(struct OamAnimation) == 0x2c ? 1 : -1];

#ifdef __cplusplus
extern "C" {
#endif

int OamAnimation_SetFrame(struct OamAnimation *, int);
int OamAnimation_Restart(struct OamAnimation *);
void OamAnimation_Update(struct OamAnimation *);

#ifdef __cplusplus
}
#endif
#endif
