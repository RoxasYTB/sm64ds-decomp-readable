#ifndef SM64DS_MATH_MTXSTACK_H
#define SM64DS_MATH_MTXSTACK_H

#include "game/game_common.h"
#include "engine/math/matrix_types.h"
#include "nitro/fx/fx_matrix33.h"
#include "nitro/fx/fx_matrix43.h"

#ifdef __cplusplus
extern "C" {
#endif

void matrix4_x3_from_rotation_x(Matrix4x3*, int);
void matrix4_x3_from_rotation_y(Matrix4x3* m, int angle);
void matrix4_x3_from_rotation_z(Matrix4x3*, int);
void matrix4_x3_from_translation(Matrix4x3* m, int x, int y, int z);
void matrix4_x3_apply_in_place_to_rotation_x(Matrix4x3*, short);
void matrix4_x3_apply_in_place_to_rotation_y(Matrix4x3* m, short angle);
void matrix4_x3_apply_in_place_to_rotation_z(Matrix4x3*, short);
void matrix4_x3_apply_in_place_to_translation(Matrix4x3* m, int x, int y, int z);
void matrix4_x3_apply_in_place_to_scale(Matrix4x3*, int, int, int);
void matrix4_x3_apply_in_place_to_rotation_xyz_ext(Matrix4x3* m, int x, int y, int z);
void matrix4_x3_apply_in_place_to_rotation_zxy_ext(Matrix4x3*, int, int, int);
void matrix4_x3_from_rotation_xyz_ext(Matrix4x3*, int, int, int);
void matrix4_x3_from_rotation_zxy_ext(Matrix4x3*, int, int, int);
void MTX_Concat43(const Matrix4x3* a, const Matrix4x3* b, Matrix4x3* out);
void MTX_Identity43_(Matrix4x3*);
void MTX_RotX43_(Matrix4x3*, int, int);
void MTX_RotY43_(Matrix4x3*, int, int);
void MTX_RotZ43_(Matrix4x3*, int, int);
void MTX_Scale43_(Matrix4x3*, int, int, int);
void MTX_Scale43_Veneer(Matrix4x3*, int, int, int);

void matrix4_x3_from_scale_rotation_translation(
        Matrix4x3*, int, int, int, unsigned short, unsigned short, unsigned short, int, int, int
);
void matrix4_x3_add_scaled_product(const Matrix4x3*, const Matrix4x3*, Matrix4x3*, fx32);
extern Matrix4x3 g_scratch_mtx;

#ifdef __cplusplus
}

struct MtxStack {
    static Matrix4x3& get()
    {
        return g_scratch_mtx;
    }
    static void copy(const Matrix4x3& m)
    {
        g_scratch_mtx = m;
    }
    static void concat(const Matrix4x3& m)
    {
        MTX_Concat43(&m, &g_scratch_mtx, &g_scratch_mtx);
    }
    static void trans_s(int x, int y, int z)
    {
        matrix4_x3_from_translation(&g_scratch_mtx, x, y, z);
    }
    static void trans_m(int x, int y, int z)
    {
        matrix4_x3_apply_in_place_to_translation(&g_scratch_mtx, x, y, z);
    }
    static void trans_m(const Vector3& t)
    {
        trans_m(t.x, t.y, t.z);
    }
    static void yrot_m(short y)
    {
        matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, y);
    }
    static void xy_zrot_m(int x, int y, int z)
    {
        matrix4_x3_apply_in_place_to_rotation_xyz_ext(&g_scratch_mtx, x, y, z);
    }
    static void xy_zrot_m(const Vector316& r)
    {
        xy_zrot_m(r.x, r.y, r.z);
    }
};

inline void MTX_MultVec33(const VecFx32* vec, const Matrix3x3* m, VecFx32* dst)
{
    MTX_MultVec33(vec, (const MtxFx33*)m, dst);
}
inline void MTX_MultVec43(const VecFx32* vec, const Matrix4x3* m, VecFx32* dst)
{
    MTX_MultVec43(vec, (const MtxFx43*)m, dst);
}
inline int MTX_Inverse43(const Matrix4x3* src, Matrix4x3* dst)
{
    return MTX_Inverse43((const MtxFx43*)src, (MtxFx43*)dst);
}
#endif

#endif
