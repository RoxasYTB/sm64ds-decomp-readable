#ifndef DBGW_KCMBG_H
#define DBGW_KCMBG_H

#include "base_types.h"
#include "engine/collision/terrain_mesh.h"
#include "engine/math/matrix_types.h"

struct dBgW_KcMbg : dBgW_Kc {
    fx32 scale;
    Matrix4x3 mat;
    Matrix4x3 inv_rot_mat;
    Matrix4x3 scaled_mat;
    Matrix4x3 inv_mat;
    s16 ang_y;
    s16 ang_vel_y;
    Vector3 pos;
    Vector3 velocity;

    bool filter_by_move_dir;
    u8 pad_131[3];
    Matrix4x3 new_scaled_mat;
    s32 inv_scale;
    Matrix4x3 inv_scaled_mat;
    Matrix4x3 prev_inv_scaled_mat;

    virtual ~dBgW_KcMbg();
    virtual void virtual08();

    virtual void get_normal(s16 tri_id, Vector3 &res);
    virtual void get_triangle_origin(s16 tri_id, Vector3 &res);
    virtual int detect_clsn(dBgCh_Gnd &ray);
    virtual int detect_clsn(dBgCh_Lin &ray);
    virtual int detect_clsn(dBgCh_SphCrr &sphere);
    virtual int transform_pos(const Vector3 &pos, Vector3 &res);
    virtual s16 get_angular_vel_y();
    virtual void get_velocity(Vector3 &res);

    dBgW_KcMbg();

    void set_file(KCLFile *file, const Matrix4x3 &mat, fx32 scale, s16 ang_y, CLPSBlock &clps);
    void Transform(const Matrix4x3 &mat, s16 ang_y);

    void world_to_local_position(const Vector3 &, Vector3 &);
    void local_to_world_position(const Vector3 &, Vector3 &);
    void world_to_local_direction(const VecFx32 &, Vector3 &);

    void local_to_world_direction(const Vector3 &, Vector3 &);

    void set_filter_by_move_dir();
};

typedef char DBgWKcMbgSizeMustBe0x1c8[sizeof(dBgW_KcMbg) == 0x1c8 ? 1 : -1];

#endif
