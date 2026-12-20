#include "base_types.h"
#include "engine/collision/terrain_mesh_moving.h"
#include "engine/collision/terrain_query_ray.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/collision/terrain_query_sphere.h"
#include "engine/collision/surface_hit.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_matrix43_internal.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "nitro/fx/fx_coprocessor.h"

dBgCh_Lin g_kc_mbg_scratch_line;

dBgW_KcMbg::dBgW_KcMbg()
{ }

dBgW_KcMbg::~dBgW_KcMbg()
{ }

void dBgW_KcMbg::set_file(KCLFile* file, const Mat4x3& matrix, fx32 scale, s16 ang_y, CLPSBlock& clps)
{
    struct Scratch {
        MtxFx43Raw rotation;
        MtxFx43Raw scaled;
        VecFx32 up;
    } scratch;
    dBgW_Kc::set_file(file, clps);
    reset();
    this->scale = scale;
    mat = matrix;
    inv_mat = mat;
    MTX_Inverse43(&inv_mat, &inv_mat);
    this->ang_y = ang_y;
    ang_vel_y = 0;
    pos.x = matrix.t.x;
    pos.y = matrix.t.y;
    pos.z = matrix.t.z;
    velocity.x = velocity.y = velocity.z = 0;
    scratch.rotation = *(MtxFx43Raw*)&mat;
    scratch.rotation.r[3].x = 0;
    scratch.rotation.r[3].y = 0;
    scratch.rotation.r[3].z = 0;
    *(MtxFx43Raw*)&inv_rot_mat = scratch.rotation;
    MTX_Inverse43(&inv_rot_mat, &inv_rot_mat);
    inv_scale = FX_Inv(scale);
    g_scratch_mtx = matrix;
    matrix4_x3_apply_in_place_to_scale(&g_scratch_mtx, this->scale, this->scale, this->scale);
    scratch.scaled = *(MtxFx43Raw*)&g_scratch_mtx;
    new_scaled_mat = g_scratch_mtx;
    *(MtxFx43Raw*)&inv_scaled_mat = scratch.scaled;
    MTX_Inverse43(&inv_scaled_mat, &inv_scaled_mat);
    prev_inv_scaled_mat = inv_scaled_mat;
    *(MtxFx43Raw*)&scaled_mat = scratch.scaled;
    scratch.up.x = 0;
    scratch.up.y = FX32_ONE;
    scratch.up.z = 0;
    world_to_local_direction(scratch.up, up_axis);
    filter_by_move_dir = false;
}

void dBgW_KcMbg::unused_hook()
{ }

void dBgW_KcMbg::transform(const Mat4x3& matrix, s16 angle)
{
    inv_mat = mat;
    MTX_Inverse43(&inv_mat, &inv_mat);

    mat = matrix;

    s16 old_angle = ang_y;
    ang_vel_y = angle - old_angle;
    ang_y = angle;

    velocity.x = matrix.t.x - pos.x;
    velocity.y = matrix.t.y - pos.y;
    velocity.z = matrix.t.z - pos.z;
    pos.x = matrix.t.x;
    pos.y = matrix.t.y;
    pos.z = matrix.t.z;

    Mat4x3 rotation = mat;
    rotation.t.x = 0;
    rotation.t.y = 0;
    rotation.t.z = 0;
    inv_rot_mat = rotation;
    MTX_Inverse43(&inv_rot_mat, &inv_rot_mat);

    scaled_mat = new_scaled_mat;
    g_scratch_mtx = matrix;
    s32 current_scale = scale;
    matrix4_x3_apply_in_place_to_scale(&g_scratch_mtx, current_scale, current_scale, current_scale);
    new_scaled_mat = g_scratch_mtx;
    prev_inv_scaled_mat = inv_scaled_mat;
    inv_scaled_mat = new_scaled_mat;
    MTX_Inverse43(&inv_scaled_mat, &inv_scaled_mat);

    FxVec3 up;
    up.x = 0;
    up.y = FX32_ONE;
    up.z = 0;
    world_to_local_direction(up, up_axis);

    if (!filter_by_move_dir)
        return;

    FxVec3 move_dir;
    get_velocity(move_dir);
    move_dir.y = 0;
    if (VEC_Mag(&move_dir) != 0) {
        set_depth_by_dir();
        VEC_Normalize(&move_dir, &move_dir);
        FxVec3 local_dir;
        world_to_local_direction(move_dir, local_dir);
        set_depth_dir(&local_dir);
        set_depth_dir_min_dot(FX32_CONST(0.9));
        clear_shallow_only();
    } else {
        set_shallow_only();
    }
}

void dBgW_KcMbg::get_normal(s16 tri_id, FxVec3& res)
{
    KCLFile* mesh = kcl_file;
    u16 normal_index = mesh->tris[tri_id].normal_idx;
    s16* packed_normal = mesh->normals[normal_index];
    FxVec3 normal;
    normal.x = packed_normal[0] << 2;
    normal.y = packed_normal[1] << 2;
    normal.z = packed_normal[2] << 2;
    local_to_world_direction(normal, res);
}

void dBgW_KcMbg::get_triangle_origin(s16 tri_id, FxVec3& res)
{
    KCLFile* mesh = kcl_file;
    u16 position_index = mesh->tris[tri_id].pos_idx;
    s32* packed_position = mesh->positions[position_index];
    FxVec3 local_origin;
    local_origin.x = packed_position[0] << 6;
    local_origin.y = packed_position[1] << 6;
    local_origin.z = packed_position[2] << 6;
    local_to_world_position(local_origin, res);
}

void dBgW_KcMbg::world_to_local_position(const FxVec3& position, FxVec3& result)
{
    MTX_MultVec43(&position, &inv_scaled_mat, &result);
}

void dBgW_KcMbg::local_to_world_position(const FxVec3& position, FxVec3& result)
{
    MTX_MultVec43(&position, &new_scaled_mat, &result);
}

void dBgW_KcMbg::world_to_local_direction(const VecFx32& direction, FxVec3& result)
{
    MTX_MultVec43(&direction, &inv_rot_mat, &result);
}

void dBgW_KcMbg::local_to_world_direction(const FxVec3& direction, FxVec3& result)
{
    Mat4x3 rotation;
    rotation = mat;
    rotation.t.x = 0;
    rotation.t.y = 0;
    rotation.t.z = 0;
    MTX_MultVec43(&direction, &rotation, &result);
}

int dBgW_KcMbg::detect_clsn(dBgCh_Gnd& ray)
{
    FxVec3 local_start;
    FxVec3 probe_pos;
    FxVec3 local_end;
    FxVec3 line_end;
    FxVec3 world_pos;

    ray.get_clsn_pos(probe_pos);
    line_end = probe_pos;

    int probe_height = ray.m_probe_height;
    if (ray.has_clsn != 0) {
        int distance_to_hit = probe_pos.y - ray.clsn_y;
        if (distance_to_hit < probe_height)
            probe_height = distance_to_hit;
    }
    line_end.y -= probe_height;

    world_to_local_position(probe_pos, local_start);
    world_to_local_position(line_end, local_end);
    g_kc_mbg_scratch_line.set_obj_and_line(local_start, local_end, 0);
    (dBgCh&)g_kc_mbg_scratch_line = ray;

    int hit = dBgW_Kc::detect_clsn(g_kc_mbg_scratch_line);
    if (hit != 0) {
        local_to_world_position(g_kc_mbg_scratch_line.line_end, world_pos);
        (dBgPi&)ray = (g_kc_mbg_scratch_line);
        ray.clsn_y = world_pos.y;
        ray.has_clsn = 1;
    }
    return hit;
}

int dBgW_KcMbg::detect_clsn(dBgCh_SphCrr& sphere)
{
    FxVec3 local_centre;
    FxVec3 local_min, local_max;
    FxVec3 scaled_min, scaled_max;
    dBgCh_SphCrr local_sphere;
    int hit;

    world_to_local_position(sphere.centre, local_centre);
    local_sphere.set_obj_and_sphere(local_centre, FX_MUL(sphere.radius, inv_scale), 0);
    local_sphere.m_wall_reject_half_extent = FX_MUL(sphere.m_wall_reject_half_extent, inv_scale);
    local_sphere.set_query_flags(sphere.flags);
    (dBgCh&)local_sphere = sphere;
    hit = dBgW_Kc::detect_clsn(local_sphere);
    if (hit) {
        local_sphere.get_push_out_bounds(&local_min, &local_max);
        scaled_min.x = FX_MUL(local_min.x, scale);
        scaled_min.y = FX_MUL(local_min.y, scale);
        scaled_min.z = FX_MUL(local_min.z, scale);
        scaled_max.x = FX_MUL(local_max.x, scale);
        scaled_max.y = FX_MUL(local_max.y, scale);
        scaled_max.z = FX_MUL(local_max.z, scale);
        sphere.expand_push_out_bounds(
                scaled_min.x, scaled_min.y, scaled_min.z, scaled_max.x, scaled_max.y, scaled_max.z
        );
        (dBgPi&)sphere = local_sphere;
        sphere.flags |= 1;
        if (local_sphere.flags & SPHCRR_FLOOR) {
            if (sphere.flags & SPHCRR_FLOOR) {
                hit &= ~1;
            } else {
                sphere.set_floor_result(local_sphere.m_clsn_result1);
            }
            sphere.flags |= SPHCRR_FLOOR;
            if (sphere.m_floor_normal.y < local_sphere.m_floor_normal.y) {
                sphere.set_floor_normal(&local_sphere.m_floor_normal.x);
            }
        }
        if (local_sphere.flags & SPHCRR_WALL) {
            sphere.set_wall_result(local_sphere.m_clsn_result2);
            sphere.flags |= SPHCRR_WALL;
        }
        if (local_sphere.flags & SPHCRR_UNDERSIDE) {
            sphere.set_under_result(local_sphere.m_clsn_result3);
            sphere.flags |= SPHCRR_UNDERSIDE;
        }
    }
    return hit;
}

int dBgW_KcMbg::detect_clsn(dBgCh_Lin& ray)
{
    FxVec3 start;
    FxVec3 end;
    FxVec3 world_pos;

    world_to_local_position(ray.start, start);
    world_to_local_position(ray.line_end, end);

    u8 had_clsn = ray.has_clsn;
    g_kc_mbg_scratch_line.set_obj_and_line(start, end, 0);
    if (had_clsn != 0)
        g_kc_mbg_scratch_line.has_clsn = 1;
    (dBgCh&)g_kc_mbg_scratch_line = ray;

    int hit = dBgW_Kc::detect_clsn(g_kc_mbg_scratch_line);
    if (hit != 0) {
        fx32 distance = g_kc_mbg_scratch_line.clsn_dist;
        local_to_world_position(g_kc_mbg_scratch_line.line_end, world_pos);
        ray.set_clsn_pos(world_pos);
        ray.clsn_dist = distance;
        (dBgPi&)ray = g_kc_mbg_scratch_line;
        ray.has_clsn = 1;
    }
    return hit;
}

int dBgW_KcMbg::transform_pos(const FxVec3& local_centre, FxVec3& res)
{
    FxVec3 local_pos;
    MTX_MultVec43(&local_centre, &inv_mat, &local_pos);
    MTX_MultVec43(&local_pos, &mat, &res);
    return 1;
}

s16 dBgW_KcMbg::get_angular_vel_y()
{
    return ang_vel_y;
}

void dBgW_KcMbg::get_velocity(FxVec3& res)
{
    res.x = velocity.x;
    res.y = velocity.y;
    res.z = velocity.z;
}

void dBgW_KcMbg::set_filter_by_move_dir()
{
    filter_by_move_dir = true;
}
