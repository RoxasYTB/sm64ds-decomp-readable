#ifndef OV007_FIGURE_H
#define OV007_FIGURE_H

#include "base_types.h"

struct MenuModel;

typedef struct MenuFigure MenuFigure;
struct MenuFigure {
    u8 index;
    u8 figure_index;

    u8 particle_index;
    char pad_03;
    struct MenuModel* model;

    int yaw;
    FxVec3 prev_pos;

    void (*update)(MenuFigure*);
#ifdef __cplusplus
    void aim_particles();
    void destroy_figure();
    void pose_figure(struct MenuModel* owner, void* view_matrix);
    void start_anim(int anim, int a2);
    int hold_anim();
#endif
};

typedef char Ov007FigureSizeMustBe0x1c[sizeof(MenuFigure) == 0x1c ? 1 : -1];

#endif
