#ifndef OV007_FIGURE_H
#define OV007_FIGURE_H

#include "base_types.h"

struct Ov007Model;

typedef struct Ov007Figure Ov007Figure;
struct Ov007Figure {
    u8 index;
    u8 figureIndex;

    u8 particleIndex;
    char pad_03;
    struct Ov007Model *model;

    int yaw;
    Vector3 prevPos;

    void (*update)(Ov007Figure *);
#ifdef __cplusplus
    void AimParticles();
    void DestroyFigure();
    void PoseFigure(struct Ov007Model *owner, void *viewMatrix);
    void StartAnim(int anim, int a2);
    int HoldAnim();
#endif
};

typedef char Ov007Figure_size_must_be_0x1c[sizeof(Ov007Figure) == 0x1c ? 1 : -1];

#endif
