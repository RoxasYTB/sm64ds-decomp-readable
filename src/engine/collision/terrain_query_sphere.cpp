#include "engine/collision/terrain_query_sphere.h"

#define SPHCRR_SKIP_EDGE_FILTER 2
#define SPHCRR_CONTACT_MASK (SPHCRR_FLOOR | SPHCRR_WALL | SPHCRR_UNDERSIDE)

dBgCh_SphCrr::dBgCh_SphCrr()
    : m_wall_reject_half_extent(0)
{ }

dBgCh_SphCrr::~dBgCh_SphCrr()
{ }

void dBgCh_SphCrr::set_obj_and_sphere(const FxVec3& pos, fx32 radius, dActor_c* actor)
{
    ((dM3dGSph&)*this).assign_from(pos, radius);
    set_actor(actor);
    reset_query();
    m_max_normal_y = FX32_ONE;
}

void dBgCh_SphCrr::reset_query()
{
    reset_displacement();
    flags &= ~SPHCRR_HIT;
    flags &= ~SPHCRR_FLOOR;
    flags &= ~SPHCRR_WALL;
    flags &= ~SPHCRR_UNDERSIDE;
    flags &= ~SPHCRR_SKIP_EDGE_FILTER;
    flags &= ~SPHCRR_RISING;
    flags &= ~SPHCRR_WATER_TRACK;
    dBgPi::reset();
    m_clsn_result1.reset();
    m_clsn_result2.reset();
    m_clsn_result3.reset();
    m_floor_normal.x = 0;
    m_floor_normal.y = -FX32_ONE;
    m_floor_normal.z = 0;
}

void dBgCh_SphCrr::reset_displacement()
{
    disp.x = disp.y = disp.z = 0;
    m_push_out_min.x = m_push_out_max.x = 0;
    m_push_out_min.y = m_push_out_max.y = 0;
    m_push_out_min.z = m_push_out_max.z = 0;
}

void dBgCh_SphCrr::expand_push_out_bounds(s32 min_x, s32 min_y, s32 min_z, s32 max_x, s32 max_y, s32 max_z)
{
    if (m_push_out_min.x > min_x)
        m_push_out_min.x = min_x;
    if (m_push_out_max.x < min_x)
        m_push_out_max.x = min_x;
    if (m_push_out_min.x > max_x)
        m_push_out_min.x = max_x;
    if (m_push_out_max.x < max_x)
        m_push_out_max.x = max_x;
    if (m_push_out_min.y > min_y)
        m_push_out_min.y = min_y;
    if (m_push_out_max.y < min_y)
        m_push_out_max.y = min_y;
    if (m_push_out_min.y > max_y)
        m_push_out_min.y = max_y;
    if (m_push_out_max.y < max_y)
        m_push_out_max.y = max_y;
    if (m_push_out_min.z > min_z)
        m_push_out_min.z = min_z;
    if (m_push_out_max.z < min_z)
        m_push_out_max.z = min_z;
    if (m_push_out_min.z > max_z)
        m_push_out_min.z = max_z;
    if (m_push_out_max.z < max_z)
        m_push_out_max.z = max_z;
}

void dBgCh_SphCrr::update_displacement()
{
    disp.x = m_push_out_min.x + m_push_out_max.x;
    disp.y = m_push_out_min.y + m_push_out_max.y;
    disp.z = m_push_out_min.z + m_push_out_max.z;
}

void dBgCh_SphCrr::get_push_out_bounds(FxVec3* out_min, FxVec3* out_max)
{
    out_min->x = m_push_out_min.x;
    out_min->y = m_push_out_min.y;
    out_min->z = m_push_out_min.z;
    out_max->x = m_push_out_max.x;
    out_max->y = m_push_out_max.y;
    out_max->z = m_push_out_max.z;
}

void dBgCh_SphCrr::record_floor_hit(int tri_id, SurfaceProps* src)
{
    m_clsn_result1.record_hit(tri_id, src);
}

void dBgCh_SphCrr::set_floor_collider(int i, int clsn_id, dActor_c* owner, dBgW* collider)
{
    m_clsn_result1.set_collider(i, clsn_id, owner, collider);
}

void dBgCh_SphCrr::record_wall_hit(int tri_id, SurfaceProps* src)
{
    m_clsn_result2.record_hit(tri_id, src);
}

void dBgCh_SphCrr::set_wall_collider(int i, int clsn_id, dActor_c* owner, dBgW* collider)
{
    m_clsn_result2.set_collider(i, clsn_id, owner, collider);
}

void dBgCh_SphCrr::record_under_hit(int tri_id, SurfaceProps* src)
{
    m_clsn_result3.record_hit(tri_id, src);
}

void dBgCh_SphCrr::set_under_collider(int i, int clsn_id, dActor_c* owner, dBgW* collider)
{
    m_clsn_result3.set_collider(i, clsn_id, owner, collider);
}

void dBgCh_SphCrr::set_floor_normal(const s32* normal)
{
    m_floor_normal.x = normal[0];
    m_floor_normal.y = normal[1];
    m_floor_normal.z = normal[2];
}

void dBgCh_SphCrr::set_query_flags(u8 flags_)
{
    flags = flags_ & ~SPHCRR_CONTACT_MASK;
}

dBgPi* dBgCh_SphCrr::get_floor_result()
{
    return &m_clsn_result1;
}

void dBgCh_SphCrr::set_floor_result(const dBgPi& result)
{
    *reinterpret_cast<u64*>(&m_clsn_result1.surface.clps)
            = *reinterpret_cast<const u64*>(&result.surface.clps);
    m_clsn_result1.surface.normal.x = result.surface.normal.x;
    m_clsn_result1.surface.normal.y = result.surface.normal.y;
    m_clsn_result1.surface.normal.z = result.surface.normal.z;
    m_clsn_result1.triangle_id = result.triangle_id;
    m_clsn_result1.collider_idx = result.collider_idx;
    m_clsn_result1.clsn_id = result.clsn_id;
    m_clsn_result1.owner = result.owner;
    m_clsn_result1.collider = result.collider;
}

dBgPi* dBgCh_SphCrr::get_wall_result()
{
    return &m_clsn_result2;
}

void dBgCh_SphCrr::set_wall_result(const dBgPi& result)
{
    *reinterpret_cast<u64*>(&m_clsn_result2.surface.clps)
            = *reinterpret_cast<const u64*>(&result.surface.clps);
    m_clsn_result2.surface.normal.x = result.surface.normal.x;
    m_clsn_result2.surface.normal.y = result.surface.normal.y;
    m_clsn_result2.surface.normal.z = result.surface.normal.z;
    m_clsn_result2.triangle_id = result.triangle_id;
    m_clsn_result2.collider_idx = result.collider_idx;
    m_clsn_result2.clsn_id = result.clsn_id;
    m_clsn_result2.owner = result.owner;
    m_clsn_result2.collider = result.collider;
}

dBgPi* dBgCh_SphCrr::get_under_result()
{
    return &m_clsn_result3;
}

void dBgCh_SphCrr::set_under_result(const dBgPi& result)
{
    *reinterpret_cast<u64*>(&m_clsn_result3.surface.clps)
            = *reinterpret_cast<const u64*>(&result.surface.clps);
    m_clsn_result3.surface.normal.x = result.surface.normal.x;
    m_clsn_result3.surface.normal.y = result.surface.normal.y;
    m_clsn_result3.surface.normal.z = result.surface.normal.z;
    m_clsn_result3.triangle_id = result.triangle_id;
    m_clsn_result3.collider_idx = result.collider_idx;
    m_clsn_result3.clsn_id = result.clsn_id;
    m_clsn_result3.owner = result.owner;
    m_clsn_result3.collider = result.collider;
}
