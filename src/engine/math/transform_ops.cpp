#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/matrix_types.h"
#include "engine/math/matrix_stack.h"

void matrix4_x3_apply_in_place_to_translation(union Matrix4x3* m_f, fx32 x, fx32 y, fx32 z)
{
    union Matrix4x3 trans;
    matrix4_x3_from_translation(&trans, x, y, z);
    MTX_Concat43(&trans, m_f, m_f);
}

void MTX_Scale43_Veneer(Matrix4x3* m, int sx, int sy, int sz)
{
    MTX_Scale43_(m, sx, sy, sz);
}

void matrix4_x3_apply_in_place_to_scale(union Matrix4x3* m_f, fx32 x, fx32 y, fx32 z)
{
    union Matrix4x3 scale;
    MTX_Scale43_(&scale, x, y, z);
    MTX_Concat43(&scale, m_f, m_f);
}

void matrix4_x3_apply_in_place_to_rotation_xyz_ext(Matrix4x3* m, int x, int y, int z)
{
    Matrix4x3 rot;
    if (z != 0) {
        matrix4_x3_from_rotation_z(&rot, z);
        MTX_Concat43(&rot, m, m);
    }
    if (y != 0) {
        matrix4_x3_from_rotation_y(&rot, y);
        MTX_Concat43(&rot, m, m);
    }
    if (x != 0) {
        matrix4_x3_from_rotation_x(&rot, x);
        MTX_Concat43(&rot, m, m);
    }
}

void matrix4_x3_apply_in_place_to_rotation_zxy_ext(Matrix4x3* m, int x, int y, int z)
{
    Matrix4x3 rot;
    if (y != 0) {
        matrix4_x3_from_rotation_y(&rot, y);
        MTX_Concat43(&rot, m, m);
    }
    if (x != 0) {
        matrix4_x3_from_rotation_x(&rot, x);
        MTX_Concat43(&rot, m, m);
    }
    if (z != 0) {
        matrix4_x3_from_rotation_z(&rot, z);
        MTX_Concat43(&rot, m, m);
    }
}

void matrix4_x3_apply_in_place_to_rotation_x(union Matrix4x3* m_f, s16 ang_x)
{
    union Matrix4x3 rot;
    matrix4_x3_from_rotation_x(&rot, ang_x);
    MTX_Concat43(&rot, m_f, m_f);
}

void matrix4_x3_apply_in_place_to_rotation_y(union Matrix4x3* m_f, s16 ang_y)
{
    union Matrix4x3 rot;
    matrix4_x3_from_rotation_y(&rot, ang_y);
    MTX_Concat43(&rot, m_f, m_f);
}

void matrix4_x3_apply_in_place_to_rotation_z(union Matrix4x3* m_f, s16 ang_z)
{
    union Matrix4x3 rot;
    matrix4_x3_from_rotation_z(&rot, ang_z);
    MTX_Concat43(&rot, m_f, m_f);
}

void matrix4_x3_from_translation(Matrix4x3* m, int x, int y, int z)
{
    m->r.m[0][0] = FX32_ONE;
    m->r.m[0][1] = 0;
    m->r.m[0][2] = 0;
    m->r.m[1][0] = 0;
    m->r.m[1][1] = FX32_ONE;
    m->r.m[1][2] = 0;
    m->r.m[2][0] = 0;
    m->r.m[2][1] = 0;
    m->r.m[2][2] = FX32_ONE;
    m->t.x = x;
    m->t.y = y;
    m->t.z = z;
}

void matrix4_x3_from_rotation_xyz_ext(Matrix4x3* m, int x, int y, int z)
{
    Matrix4x3 rot;
    if (z != 0)
        matrix4_x3_from_rotation_z(m, z);
    else
        *m = g_identity_matrix4x3;
    if (y != 0) {
        matrix4_x3_from_rotation_y(&rot, y);
        MTX_Concat43(&rot, m, m);
    }
    if (x != 0) {
        matrix4_x3_from_rotation_x(&rot, x);
        MTX_Concat43(&rot, m, m);
    }
}

void matrix4_x3_from_rotation_zxy_ext(Matrix4x3* m, int x, int y, int z)
{
    Matrix4x3 rot;
    if (y != 0)
        matrix4_x3_from_rotation_y(m, y);
    else
        *m = g_identity_matrix4x3;
    if (x != 0) {
        matrix4_x3_from_rotation_x(&rot, x);
        MTX_Concat43(&rot, m, m);
    }
    if (z != 0) {
        matrix4_x3_from_rotation_z(&rot, z);
        MTX_Concat43(&rot, m, m);
    }
}

void matrix4_x3_from_rotation_x(Matrix4x3* m, int angle)
{
    int a = (unsigned short)angle >> 4;
    MTX_RotX43_(m, FX_SinIdx(a), FX_CosIdx(a));
}

void matrix4_x3_from_rotation_y(Matrix4x3* m, int angle)
{
    int a = (unsigned short)angle >> 4;
    MTX_RotY43_(m, FX_SinIdx(a), FX_CosIdx(a));
}

void matrix4_x3_from_rotation_z(Matrix4x3* m, int angle)
{
    int a = (unsigned short)angle >> 4;
    MTX_RotZ43_(m, FX_SinIdx(a), FX_CosIdx(a));
}
