#include "base_types.h"
#include "engine/collision/terrain_mesh_moving_scaled.h"
#include "engine/collision/terrain_query_ray.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/collision/terrain_query_sphere.h"
#include "engine/collision/surface_hit.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"

extern "C" {
extern dBgCh_Lin g_kc_mbg_scratch_line;
}

dBgW_KcMbgSclY::dBgW_KcMbgSclY() {}

dBgW_KcMbgSclY::~dBgW_KcMbgSclY() {}

void dBgW_KcMbgSclY::set_file(KCLFile *file, const Matrix4x3 &mat, fx32 scale, s16 ang_y,
                             CLPSBlock &clps) {
    dBgW_KcMbg::set_file(file, mat, scale, ang_y, clps);
    scale_y = FX32_ONE;
    inv_scale_y = FX32_ONE;
}

void dBgW_KcMbgSclY::set_scale_y(fx32 new_scale_y) {
    scale_y = new_scale_y;
    if (scale_y == 0)
        return;
    inv_scale_y = FX_Inv(scale_y);
}

s32 dBgW_KcMbgSclY::get_scale_y() {
    return scale_y;
}

void dBgW_KcMbgSclY::to_collider_space(Vector3 *world_pos, Vector3 *local_pos) {
    MTX_MultVec43(world_pos, &inv_scaled_mat, local_pos);
    fx32 inverse_vertical_scale = inv_scale_y;
    if (inverse_vertical_scale == FX32_ONE)
        return;
    local_pos->y = FX_MUL(local_pos->y, inverse_vertical_scale);
}

void dBgW_KcMbgSclY::to_world_space(Vector3 *local_pos, Vector3 *world_pos) {
    Vector3 scaled_pos;
    scaled_pos.x = local_pos->x;
    scaled_pos.y = local_pos->y;
    scaled_pos.z = local_pos->z;
    if (scale_y != FX32_ONE) {
        fx32 vertical_scale = scale_y;
        scaled_pos.y = FX_MUL(scaled_pos.y, vertical_scale);
    }
    MTX_MultVec43(&scaled_pos, &new_scaled_mat, world_pos);
}

void dBgW_KcMbgSclY::virtual08() {}

int dBgW_KcMbgSclY::detect_clsn(dBgCh_Gnd &ground) {
    Vector3 local_start;
    Vector3 probe_pos;
    Vector3 local_end;
    Vector3 line_end;

    ground.get_clsn_pos(probe_pos);
    line_end = probe_pos;

    int probe_height = ground.m_probe_height;
    if (ground.has_clsn != 0) {
        int distance_to_hit = probe_pos.y - ground.clsn_y;
        if (distance_to_hit < probe_height)
            probe_height = distance_to_hit;
    }
    line_end.y -= probe_height;

    to_collider_space(&probe_pos, &local_start);
    to_collider_space(&line_end, &local_end);

    dBgCh_Lin ray;
    ray.set_obj_and_line(local_start, local_end, 0);
    (dBgCh &)ray = ground;

    int hit = dBgW_Kc::detect_clsn(ray);
    if (hit != 0) {
        Vector3 clsn_pos = ray.get_clsn_pos();
        Vector3 world_pos;
        to_world_space(&clsn_pos, &world_pos);
        (dBgPi &)ground = (dBgPi &)ray;
        ground.clsn_y = world_pos.y;
        ground.has_clsn = 1;
    }
    return hit;
}

int dBgW_KcMbgSclY::detect_clsn(dBgCh_SphCrr &sphere) {
    Vector3 centre;
    Vector3 local_centre;
    Vector3 local_min, local_max;
    Vector3 scaled_min, scaled_max;
    int inverse_scale;
    int local_radius;
    int local_extra_extent;
    int hit;

    sphere.get_centre(centre);
    to_collider_space(&centre, &local_centre);

    inverse_scale = inv_scale;
    local_radius = FX_MUL(sphere.radius, inverse_scale);
    local_extra_extent = FX_MUL(sphere.m_wall_reject_half_extent, inverse_scale);

    dBgCh_SphCrr local_sphere;
    local_sphere.set_obj_and_sphere(local_centre, local_radius, 0);
    local_sphere.m_wall_reject_half_extent = local_extra_extent;
    local_sphere.set_query_flags(sphere.flags);
    (dBgCh &)local_sphere = sphere;
    hit = dBgW_Kc::detect_clsn(local_sphere);
    if (hit) {
        local_sphere.get_push_out_bounds(&local_min, &local_max);
        scaled_min.x = FX_MUL(local_min.x, scale);
        scaled_min.y = FX_MUL(local_min.y, scale);
        scaled_min.z = FX_MUL(local_min.z, scale);
        scaled_max.x = FX_MUL(local_max.x, scale);
        scaled_max.y = FX_MUL(local_max.y, scale);
        scaled_max.z = FX_MUL(local_max.z, scale);
        sphere.expand_push_out_bounds(scaled_min.x, scaled_min.y, scaled_min.z, scaled_max.x, scaled_max.y,
                                   scaled_max.z);
        (dBgPi &)sphere = (dBgPi &)local_sphere;
        sphere.flags |= 1;
        if (local_sphere.flags & SPHCRR_FLOOR) {
            if (sphere.flags & SPHCRR_FLOOR) {
                hit &= ~1;
            } else {
                sphere.set_floor_result(*local_sphere.get_floor_result());
            }
            sphere.flags |= SPHCRR_FLOOR;
            if (sphere.m_floor_normal.y < local_sphere.m_floor_normal.y) {
                sphere.set_floor_normal(&local_sphere.m_floor_normal.x);
            }
        }
        if (local_sphere.flags & SPHCRR_WALL) {
            sphere.set_wall_result(*local_sphere.get_wall_result());
            sphere.flags |= SPHCRR_WALL;
        }
        if (local_sphere.flags & SPHCRR_UNDERSIDE) {
            sphere.set_under_result(*local_sphere.get_under_result());
            sphere.flags |= SPHCRR_UNDERSIDE;
        }
    }
    return hit;
}

int dBgW_KcMbgSclY::detect_clsn(dBgCh_Lin &ray) {
    Vector3 start, end, world_pos;

    to_collider_space(&ray.start, &start);
    to_collider_space(&ray.line_end, &end);

    u8 had_clsn = ray.has_clsn;
    g_kc_mbg_scratch_line.set_obj_and_line(start, end, 0);
    if (had_clsn != 0)
        g_kc_mbg_scratch_line.has_clsn = 1;
    (dBgCh &)g_kc_mbg_scratch_line = ray;

    int hit = dBgW_Kc::detect_clsn(g_kc_mbg_scratch_line);
    if (hit != 0) {
        fx32 dist = g_kc_mbg_scratch_line.clsn_dist;
        to_world_space(&g_kc_mbg_scratch_line.line_end, &world_pos);
        ray.set_clsn_pos(world_pos);
        ray.clsn_dist = dist;
        (dBgPi &)ray = g_kc_mbg_scratch_line;
        ray.has_clsn = 1;
    }
    return hit;
}

void dBgW_KcMbgSclY::get_normal(s16 tri_id, Vector3 &res) {
    KCLFile *mesh = kcl_file;
    u16 normal_index = mesh->tris[tri_id].normal_idx;
    s16 *packed_normal = mesh->normals[normal_index];
    Vector3 normal;
    fx32 vertical_scale;
    normal.x = packed_normal[0] << 2;
    normal.y = packed_normal[1] << 2;
    normal.z = packed_normal[2] << 2;
    vertical_scale = scale_y;
    normal.x = FX_MUL(normal.x, vertical_scale);
    vertical_scale = scale_y;
    normal.z = FX_MUL(normal.z, vertical_scale);
    VEC_Normalize(&normal, &normal);
    local_to_world_direction(normal, res);
}
