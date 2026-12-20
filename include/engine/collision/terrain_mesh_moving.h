#ifndef DBGW_KCMBG_H
#define DBGW_KCMBG_H

#include "base_types.h"
#include "engine/collision/terrain_mesh.h"
#include "engine/math/matrix_types.h"

struct dBgW_KcMbg : dBgW_Kc {
    fx32 scale;
    Mat4x3 mat;
    Mat4x3 inv_rot_mat;
    Mat4x3 scaled_mat;
    Mat4x3 inv_mat;
    s16 ang_y;
    s16 ang_vel_y;
    FxVec3 pos;
    FxVec3 velocity;

    bool filter_by_move_dir;
    u8 pad_131[3];
    Mat4x3 new_scaled_mat;
    s32 inv_scale;
    Mat4x3 inv_scaled_mat;
    Mat4x3 prev_inv_scaled_mat;

    virtual ~dBgW_KcMbg();
    virtual void unused_hook();

    virtual void get_normal(s16 tri_id, FxVec3& res);
    virtual void get_triangle_origin(s16 tri_id, FxVec3& res);
    virtual int detect_clsn(dBgCh_Gnd& ray);
    virtual int detect_clsn(dBgCh_Lin& ray);
    virtual int detect_clsn(dBgCh_SphCrr& sphere);
    virtual int transform_pos(const FxVec3& pos, FxVec3& res);
    virtual s16 get_angular_vel_y();
    virtual void get_velocity(FxVec3& res);

    dBgW_KcMbg();

    void set_file(KCLFile* file, const Mat4x3& mat, fx32 scale, s16 ang_y, CLPSBlock& clps);
    void transform(const Mat4x3& mat, s16 ang_y);

    void world_to_local_position(const FxVec3&, FxVec3&);
    void local_to_world_position(const FxVec3&, FxVec3&);
    void world_to_local_direction(const VecFx32&, FxVec3&);

    void local_to_world_direction(const FxVec3&, FxVec3&);

    void set_filter_by_move_dir();
};

typedef char DBgWKcMbgSizeMustBe0x1c8[sizeof(dBgW_KcMbg) == 0x1c8 ? 1 : -1];

#endif
