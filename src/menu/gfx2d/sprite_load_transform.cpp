#include "menu/gfx2d/menu_sprite.h"
#include "engine/math/matrix_types.h"
#include "nitro/gx/gx_3d_immediate_commands.h"
#include "menu/util/menu_math.h"
#include "nitro/fx/fx_matrix33.h"
#include "nitro/gx/gx_3d_immediate.h"

void Ov007Sprite::LoadTransform() {
    int vec[3];
    Matrix3x3 mtx;
    vec[0] = pos.x + posOffset.x;
    vec[1] = pos.y + posOffset.y;
    vec[2] = pos.z + posOffset.z;
    MTX_Identity33_(&mtx);
    Math_RotateXYZ33(&mtx, rotX, rotY, rotZ);
    G3_MultTransMtx33((int *)&mtx, vec);
    G3_Scale(scaleX, scaleY, FX32_ONE);
}
