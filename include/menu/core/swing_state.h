#ifndef OV007_SWING_H
#define OV007_SWING_H

#include "base_types.h"
#include "menu/doodle/spring.h"
#include "menu/gfx3d/menu_mesh.h"

struct MenuSwing;

typedef struct MenuSwingParams {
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
    MenuSwing* create_swing();
#endif
} MenuSwingParams;

typedef char Ov007SwingParamsSizeMustBe0x30[sizeof(MenuSwingParams) == 0x30 ? 1 : -1];

typedef struct MenuSwing {
    MenuMesh* mesh;
    MenuSwingParams* params;
    int mesh_point;
    VecFx32 anchor;

    VecFx32* chain_positions;

    MenuPointList* chain;
    VecFx32 x_point_pos[2];
    VecFx32 y_point_pos[2];
    MenuFollower* x_points[2];
    MenuFollower* y_points[2];
    MenuLink* x_links[2];
    MenuLink* y_links[2];
#ifdef __cplusplus
    void free_swing();
    void place_swing(VecFx32* pos, int w, int h);
    void bind_to_mesh(MenuMesh* mesh);
    void step_swing(int shift);
    void get_sprite_offset(VecFx32* offset, u16* rot_x, u16* rot_y);
#endif
} MenuSwing;

typedef char Ov007SwingSizeMustBe0x70[sizeof(MenuSwing) == 0x70 ? 1 : -1];

#endif
