#include "menu/gfx2d/menu_sprite.h"
#include "engine/math/matrix_types.h"
#include "nitro/gx/gx_3d_immediate_commands.h"
#include "menu/util/menu_math.h"
#include "nitro/fx/fx_matrix33.h"
#include "nitro/gx/gx_3d_immediate.h"

void Ov007Sprite::load_transform() {
    int vec[3];
    Matrix3x3 mtx;
    vec[0] = pos.x + pos_offset.x;
    vec[1] = pos.y + pos_offset.y;
    vec[2] = pos.z + pos_offset.z;
    MTX_Identity33_(&mtx);
    math_rotate_xyz33(&mtx, rot_x, rot_y, rot_z);
    G3_MultTransMtx33((int *)&mtx, vec);
    G3_Scale(scale_x, scale_y, FX32_ONE);
}
