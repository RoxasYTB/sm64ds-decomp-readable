#ifndef OV007_SWING_H
#define OV007_SWING_H

#include "base_types.h"
#include "menu/doodle/spring.h"
#include "menu/gfx3d/menu_mesh.h"

struct Ov007Swing;

typedef struct Ov007SwingParams {
    int chain_length;
    int chain_point_mass;

    s32 chain_stiffness;
    s32 chain_damping;
    s32 normal_scale;
    int side_point_mass;
    s32 side_stiffness;
    s32 side_damping;
    char pad_20[8];

    u16 max_rot_x;
    u16 max_rot_y;
    s16 max_normal_x;
    s16 max_normal_y;
#ifdef __cplusplus
    Ov007Swing *create_swing();
#endif
} Ov007SwingParams;

typedef char Ov007SwingParamsSizeMustBe0x30[sizeof(Ov007SwingParams) == 0x30 ? 1 : -1];

typedef struct Ov007Swing {
    Ov007Mesh *mesh;
    Ov007SwingParams *params;
    int mesh_point;
    VecFx32 anchor;

    VecFx32 *chain_positions;

    Ov007PointList *chain;
    VecFx32 x_point_pos[2];
    VecFx32 y_point_pos[2];
    Ov007Follower *x_points[2];
    Ov007Follower *y_points[2];
    Ov007Link *x_links[2];
    Ov007Link *y_links[2];
#ifdef __cplusplus
    void free_swing();
    void place_swing(VecFx32 *pos, int w, int h);
    void bind_to_mesh(Ov007Mesh *mesh);
    void step_swing(int shift);
    void get_sprite_offset(VecFx32 *offset, u16 *rot_x, u16 *rot_y);
#endif
} Ov007Swing;

typedef char Ov007SwingSizeMustBe0x70[sizeof(Ov007Swing) == 0x70 ? 1 : -1];

#endif
