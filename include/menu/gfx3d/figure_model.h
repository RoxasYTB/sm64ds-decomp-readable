#ifndef OV007_FIGURE_H
#define OV007_FIGURE_H

#include "base_types.h"

struct Ov007Model;

typedef struct Ov007Figure Ov007Figure;
struct Ov007Figure {
    u8 index;
    u8 figure_index;

    u8 particle_index;
    char pad_03;
    struct Ov007Model *model;

    int yaw;
    Vector3 prev_pos;

    void (*update)(Ov007Figure *);
#ifdef __cplusplus
    void aim_particles();
    void destroy_figure();
    void pose_figure(struct Ov007Model *owner, void *view_matrix);
    void start_anim(int anim, int a2);
    int hold_anim();
#endif
};

typedef char Ov007FigureSizeMustBe0x1c[sizeof(Ov007Figure) == 0x1c ? 1 : -1];

#endif
