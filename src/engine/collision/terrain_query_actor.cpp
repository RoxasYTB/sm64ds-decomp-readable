#include "base_types.h"
#include "game/game_common.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/collision/terrain_mesh.h"
#include "game/actor/game_actor.h"
#include "game/player/player_actor.h"

#define DBGCH_FLOOR_FLAT_NORMAL_Y 0xf20
#define DBGCH_NORMAL_WALL         1
#define DBGCH_NORMAL_UNDERSIDE    2
#define DBGCH_SPHERE_SKIP_EDGE_FILTER    2
#define DBGCH_ACTR_SKIP_EDGE_FILTER       0x200
#define DBGCH_ACTR_SNAP_TO_SURFACE       0x400
#define DBGCH_ACTR_IGNORE_PLATFORM_MOTION       0x800

extern "C" { }
int surface_info_get_normal(int p);
void d_bg_s_ride_call_back(dBgPi* hit, dActor_c* rider);
void d_bg_s_move_bg_crr_pos(dBgPi* hit, FxVec3* pos, Vector316* motion_ang, Vector316* ang);
int clps_is_water(int* p);

dBgCh_Actr::dBgCh_Actr()
{ }

dBgCh_Actr::~dBgCh_Actr()
{ }

void dBgCh_Actr::init(dActor_c* actor, fx32 radius, fx32 height, Vector316* a, Vector316* b)
{
    m_actor = actor;
    m_radius = radius;
    m_height = height;
    m_flags = 0;
    m_sphere_clsn.m_motion_ang_ptr = a;
    m_ang_ptr = b;
    m_max_normal_y = FX32_ONE;
}

void d_bg_ch_actr_latch_ground_normal(dBgCh_Actr* clsn)
{
    const int* src;

    clsn->m_flags &= ~BGCH_ACTR_GROUND_NORMAL;
    if (clsn->is_on_ground() == 0)
        return;
    if (((daPly_c*)clsn->m_actor)->is_in_air())
        return;
    clsn->m_flags |= BGCH_ACTR_GROUND_NORMAL;
    src = &clsn->m_sphere_clsn.m_floor_normal.x;
    clsn->m_ground_normal.x = src[0];
    clsn->m_ground_normal.y = src[1];
    clsn->m_ground_normal.z = src[2];
}

void dBgCh_Actr::snap_to_ground_on_landing()
{
    if ((m_sphere_clsn.flags & SPHCRR_HIT) == 0)
        return;
    if ((m_sphere_clsn.flags & SPHCRR_WALL) == 0)
        return;
    if ((m_flags & BGCH_ACTR_GROUND_NORMAL) == 0)
        return;
    if (m_ground_normal.y >= DBGCH_FLOOR_FLAT_NORMAL_Y)
        return;
    if (((daPly_c*)m_actor)->is_in_air())
        return;
    {
        FxVec3 probe;
        FxVec3* actorPos = &m_actor->m_pos;
        dBgCh_Gnd ground;
        probe.x = actorPos->x;
        probe.y = actorPos->y + m_radius;
        probe.z = actorPos->z;
        ground.set_obj_and_pos(probe, m_actor);
        if (ground.detect_clsn() != 0) {
            int ground_y = ground.clsn_y;
            int diff = actorPos->y - ground_y;
            if (diff > 0 && diff < (m_radius << 1)) {
                actorPos->y = ground_y;
                m_sphere_clsn.flags |= SPHCRR_FLOOR;
                m_sphere_clsn.m_clsn_result1 = ground;
                set_ground_flag();
            }
        }
    }
}

void dBgCh_Actr::commit_floor_hit(s32 was_on_ground)
{
    if (was_on_ground == 0)
        set_just_hit_ground_flag();
    d_bg_s_ride_call_back(get_floor_result(), m_actor);
    set_ground_flag();
    if (get_lim_mov_flag() == 0)
        m_actor->m_speed.y = 0;
}

void dBgCh_Actr::update_discrete_no_lava()
{
    int onGround;
    int y;
    struct FxVec3 sphere;
    struct FxVec3* disp;
    struct FxVec3* pos = &m_actor->m_pos;
    struct FxVec3* prev = &m_actor->m_prev_pos;

    if (is_on_ground() && follows_platform_motion() && should_update_pos()) {
        d_bg_s_move_bg_crr_pos(
                m_sphere_clsn.get_floor_result(), pos, m_sphere_clsn.m_motion_ang_ptr, m_ang_ptr
        );
    }
    onGround = is_on_ground();
    clear_all_ground_flags();
    sphere.x = pos->x;
    y = pos->y;
    sphere.y = y;
    sphere.z = pos->z;
    sphere.y = y + m_height;
    m_sphere_clsn.set_obj_and_sphere(sphere, m_radius, m_actor);
    m_sphere_clsn.m_max_normal_y = m_max_normal_y;
    if (pos->y - prev->y > 0) {
        m_sphere_clsn.flags |= SPHCRR_RISING;
    }
    if (m_sphere_clsn.detect_clsn()) {
        disp = &m_sphere_clsn.disp;
        if (m_sphere_clsn.flags & SPHCRR_FLOOR) {
            commit_floor_hit(onGround);
        }
        if (should_update_pos()) {
            pos->x += disp->x;
            if (should_update_pos_y()) {
                pos->y += disp->y;
            }
            pos->z += disp->z;
        }
    }
    if (onGround == 0)
        return;
    if (is_on_ground())
        return;
    set_left_ground_flag();
}

void dBgCh_Actr::update_discrete_no_lava_2()
{
    int onGround;
    int y;
    struct FxVec3 sphere;
    struct FxVec3* disp;
    struct FxVec3* pos = &m_actor->m_pos;
    dActor_c* actor = m_actor;

    onGround = is_on_ground();
    clear_all_ground_flags();
    sphere.x = pos->x;
    y = pos->y;
    sphere.y = y;
    sphere.z = pos->z;
    sphere.y = y + m_height;
    m_sphere_clsn.set_obj_and_sphere(sphere, m_radius, m_actor);
    m_sphere_clsn.m_max_normal_y = m_max_normal_y;
    if (pos->y - actor->m_prev_pos.y > 0) {
        m_sphere_clsn.flags |= SPHCRR_RISING;
    }
    if (m_sphere_clsn.detect_clsn_slot0()) {
        disp = &m_sphere_clsn.disp;
        if (m_sphere_clsn.flags & SPHCRR_FLOOR) {
            commit_floor_hit(onGround);
        }
        if (should_update_pos()) {
            pos->x += disp->x;
            if (should_update_pos_y()) {
                pos->y += disp->y;
            }
            pos->z += disp->z;
        }
    }
    if (onGround == 0)
        return;
    if (is_on_ground())
        return;
    set_left_ground_flag();
}

void dBgCh_Actr::update_continuous_except_slot0()
{
    bool hit_floor;
    bool hit_wall;
    int height;
    int onGround;
    FxVec3* pos;
    FxVec3* prev;
    bool floorCommitted;
    dActor_c* a;

    a = m_actor;
    pos = &a->m_pos;
    prev = &a->m_prev_pos;

    if (is_on_ground() && follows_platform_motion() && should_update_pos())
        d_bg_s_move_bg_crr_pos(
                m_sphere_clsn.get_floor_result(), pos, m_sphere_clsn.m_motion_ang_ptr, m_ang_ptr
        );

    hit_floor = false;
    dBgPi floorHit;
    hit_wall = false;
    dBgPi wall_hit;
    FxVec3 line_start, line_end;

    height = m_height;
    {
        int tx = prev->x;
        int tz = prev->z;
        int ty = prev->y + height;
        line_start.x = tx;
        line_start.y = ty;
        line_start.z = tz;
    }
    {
        int tx = pos->x;
        int tz = pos->z;
        int ty = pos->y + height;
        line_end.x = tx;
        line_end.y = ty;
        line_end.z = tz;
    }
    m_raycast_line.set_obj_and_line(line_start, line_end, m_actor);
    if (m_raycast_line.detect_clsn_except_slot0()) {
        int band;
        FxVec3 clsn_pos = m_raycast_line.get_clsn_pos();
        FxVec3 normal, new_start, new_end;
        m_raycast_line.surface.copy_normal_to(normal);
        new_start.x = clsn_pos.x + (normal.x >> 2);
        new_start.y = (normal.y >> 2) + clsn_pos.y;
        new_start.z = clsn_pos.z + (normal.z >> 2);
        new_end.x = new_start.x;
        new_end.y = new_start.y - height;
        new_end.z = new_start.z;
        band = dBgW_Kc::classify_normal_y(normal.y);
        if (band == 1) {
            hit_wall = true;
            m_raycast_line.copy_to(wall_hit);
        } else if (band == 0) {
            hit_floor = true;
            m_raycast_line.copy_to(floorHit);
        }
        m_raycast_line.set_obj_and_line(new_start, new_end, m_actor);
        if (m_raycast_line.detect_clsn_except_slot0()) {
            FxVec3 clsn_pos2 = m_raycast_line.get_clsn_pos();
            FxVec3 normal2;
            m_raycast_line.surface.copy_normal_to(normal2);
            if (dBgW_Kc::classify_normal_y(normal2.y) == 0) {
                hit_floor = true;
                m_raycast_line.copy_to(floorHit);
            }
            if (should_update_pos()) {
                pos->x = clsn_pos2.x - (normal2.x >> 2);
                pos->y = clsn_pos2.y - (normal2.y >> 2) - (height >> 1);
                pos->z = clsn_pos2.z - (normal2.z >> 2);
            }
        } else if (should_update_pos()) {
            pos->x = new_start.x;
            pos->y = new_start.y - height;
            pos->z = new_start.z;
        }
    }

    onGround = is_on_ground();
    floorCommitted = false;
    clear_all_ground_flags();
    FxVec3 sphere;
    sphere.x = pos->x;
    sphere.y = pos->y;
    sphere.z = pos->z;
    sphere.y += height;
    m_sphere_clsn.set_obj_and_sphere(sphere, m_radius, m_actor);
    if (is_water_track_flag_clear() == 0)
        m_sphere_clsn.flags |= SPHCRR_WATER_TRACK;
    m_sphere_clsn.m_max_normal_y = m_max_normal_y;
    if (pos->y - prev->y > 0)
        m_sphere_clsn.flags |= SPHCRR_RISING;
    if (hit_floor) {
        m_sphere_clsn.flags |= SPHCRR_FLOOR;
        m_sphere_clsn.set_floor_result(floorHit);
        m_sphere_clsn.flags |= SPHCRR_HIT;
        (dBgPi&)m_sphere_clsn = floorHit;
        commit_floor_hit(onGround);
        floorCommitted = true;
    }
    if (hit_wall) {
        m_sphere_clsn.flags |= SPHCRR_WALL;
        m_sphere_clsn.set_wall_result(wall_hit);
        m_sphere_clsn.flags |= SPHCRR_HIT;
        (dBgPi&)m_sphere_clsn = wall_hit;
    }
    if (m_sphere_clsn.detect_clsn_except_slot0()) {
        FxVec3* disp = &m_sphere_clsn.disp;
        if ((m_sphere_clsn.flags & SPHCRR_FLOOR) && !floorCommitted)
            commit_floor_hit(onGround);
        if (should_update_pos()) {
            pos->x += disp->x;
            if (should_update_pos_y())
                pos->y += disp->y;
            pos->z += disp->z;
        }
    }
    if (onGround && is_on_ground() == 0)
        set_left_ground_flag();
}

void dBgCh_Actr::update_continuous()
{
    bool hit_floor;
    bool hit_wall;
    int height;
    int onGround;
    FxVec3* pos;
    FxVec3* prev;
    bool floorCommitted;
    dActor_c* a;

    a = m_actor;
    pos = &a->m_pos;
    prev = &a->m_prev_pos;

    if (is_on_ground() && follows_platform_motion() && should_update_pos())
        d_bg_s_move_bg_crr_pos(
                m_sphere_clsn.get_floor_result(), pos, m_sphere_clsn.m_motion_ang_ptr, m_ang_ptr
        );

    hit_floor = false;
    dBgPi floorHit;
    hit_wall = false;
    dBgPi wall_hit;
    FxVec3 line_start, line_end;

    height = m_height;
    {
        int tx = prev->x;
        int tz = prev->z;
        int ty = prev->y + height;
        line_start.x = tx;
        line_start.y = ty;
        line_start.z = tz;
    }
    {
        int tx = pos->x;
        int tz = pos->z;
        int ty = pos->y + height;
        line_end.x = tx;
        line_end.y = ty;
        line_end.z = tz;
    }
    m_raycast_line.set_obj_and_line(line_start, line_end, m_actor);
    if (m_raycast_line.detect_clsn()) {
        int band;
        FxVec3 clsn_pos = m_raycast_line.get_clsn_pos();
        FxVec3 normal, new_start, new_end;
        m_raycast_line.surface.copy_normal_to(normal);
        new_start.x = clsn_pos.x + (normal.x >> 2);
        new_start.y = (normal.y >> 2) + clsn_pos.y;
        new_start.z = clsn_pos.z + (normal.z >> 2);
        new_end.x = new_start.x;
        new_end.y = new_start.y - height;
        new_end.z = new_start.z;
        band = dBgW_Kc::classify_normal_y(normal.y);
        if (band == 1) {
            hit_wall = true;
            m_raycast_line.copy_to(wall_hit);
        } else if (band == 0) {
            hit_floor = true;
            m_raycast_line.copy_to(floorHit);
        }
        m_raycast_line.set_obj_and_line(new_start, new_end, m_actor);
        if (m_raycast_line.detect_clsn()) {
            FxVec3 clsn_pos2 = m_raycast_line.get_clsn_pos();
            FxVec3 normal2;
            m_raycast_line.surface.copy_normal_to(normal2);
            if (dBgW_Kc::classify_normal_y(normal2.y) == 0) {
                hit_floor = true;
                m_raycast_line.copy_to(floorHit);
            }
            if (should_update_pos()) {
                pos->x = clsn_pos2.x - (normal2.x >> 2);
                pos->y = clsn_pos2.y - (normal2.y >> 2) - (height >> 1);
                pos->z = clsn_pos2.z - (normal2.z >> 2);
            }
        } else if (should_update_pos()) {
            pos->x = new_start.x;
            pos->y = new_start.y - height;
            pos->z = new_start.z;
        }
    }

    onGround = is_on_ground();
    floorCommitted = false;
    clear_all_ground_flags();
    FxVec3 sphere;
    sphere.x = pos->x;
    sphere.y = pos->y;
    sphere.z = pos->z;
    sphere.y += height;
    m_sphere_clsn.set_obj_and_sphere(sphere, m_radius, m_actor);
    if (is_water_track_flag_clear() == 0)
        m_sphere_clsn.flags |= SPHCRR_WATER_TRACK;
    m_sphere_clsn.m_max_normal_y = m_max_normal_y;
    if (pos->y - prev->y > 0)
        m_sphere_clsn.flags |= SPHCRR_RISING;
    if (hit_floor) {
        m_sphere_clsn.flags |= SPHCRR_FLOOR;
        m_sphere_clsn.set_floor_result(floorHit);
        m_sphere_clsn.flags |= SPHCRR_HIT;
        (dBgPi&)m_sphere_clsn = floorHit;
        commit_floor_hit(onGround);
        floorCommitted = true;
    }
    if (hit_wall) {
        m_sphere_clsn.flags |= SPHCRR_WALL;
        m_sphere_clsn.set_wall_result(wall_hit);
        m_sphere_clsn.flags |= SPHCRR_HIT;
        (dBgPi&)m_sphere_clsn = wall_hit;
    }
    if (m_sphere_clsn.detect_clsn()) {
        FxVec3* disp = &m_sphere_clsn.disp;
        if ((m_sphere_clsn.flags & SPHCRR_FLOOR) && !floorCommitted)
            commit_floor_hit(onGround);
        if (should_update_pos()) {
            pos->x += disp->x;
            if (should_update_pos_y())
                pos->y += disp->y;
            pos->z += disp->z;
        }
    }
    if (onGround && is_on_ground() == 0)
        set_left_ground_flag();
}

void dBgCh_Actr::update_continuous_no_lava()
{
    bool hit_floor;
    bool hit_wall;
    int height;
    int onGround;
    FxVec3* pos;
    FxVec3* prev;
    bool floorCommitted;

    {
        dActor_c* a = m_actor;
        pos = &a->m_pos;
        prev = &a->m_prev_pos;
    }

    hit_floor = false;
    dBgPi floorHit;
    hit_wall = false;
    dBgPi wall_hit;
    FxVec3 line_start, line_end;

    height = m_height;
    {
        int tx = prev->x;
        int tz = prev->z;
        int ty = prev->y + height;
        line_start.x = tx;
        line_start.y = ty;
        line_start.z = tz;
    }
    {
        int tx = pos->x;
        int tz = pos->z;
        int ty = pos->y + height;
        line_end.x = tx;
        line_end.y = ty;
        line_end.z = tz;
    }
    m_raycast_line.set_obj_and_line(line_start, line_end, m_actor);
    if (m_raycast_line.detect_clsn_slot0()) {
        int band;
        FxVec3 clsn_pos = m_raycast_line.get_clsn_pos();
        FxVec3 normal, new_start, new_end;
        m_raycast_line.surface.copy_normal_to(normal);
        new_start.x = clsn_pos.x + (normal.x >> 2);
        new_start.y = (normal.y >> 2) + clsn_pos.y;
        new_start.z = clsn_pos.z + (normal.z >> 2);
        new_end.x = new_start.x;
        new_end.y = new_start.y - height;
        new_end.z = new_start.z;
        band = dBgW_Kc::classify_normal_y(normal.y);
        if (band == 1) {
            hit_wall = true;
            m_raycast_line.copy_to(wall_hit);
        }
        m_raycast_line.set_obj_and_line(new_start, new_end, m_actor);
        if (m_raycast_line.detect_clsn_slot0()) {
            FxVec3 clsn_pos2 = m_raycast_line.get_clsn_pos();
            FxVec3 normal2;
            m_raycast_line.surface.copy_normal_to(normal2);
            if (dBgW_Kc::classify_normal_y(normal2.y) == 0) {
                hit_floor = true;
                m_raycast_line.copy_to(floorHit);
            }
            if (should_update_pos()) {
                pos->x = clsn_pos2.x - (normal2.x >> 2);
                pos->y = clsn_pos2.y - (normal2.y >> 2) - (height >> 1);
                pos->z = clsn_pos2.z - (normal2.z >> 2);
            }
        } else if (should_update_pos()) {
            pos->x = new_start.x;
            pos->y = new_start.y - height;
            pos->z = new_start.z;
        }
    }

    onGround = is_on_ground();
    clear_all_ground_flags();
    floorCommitted = false;
    FxVec3 sphere;
    sphere.x = pos->x;
    sphere.y = pos->y;
    sphere.z = pos->z;
    sphere.y += height;
    m_sphere_clsn.set_obj_and_sphere(sphere, m_radius, m_actor);
    m_sphere_clsn.m_max_normal_y = m_max_normal_y;
    if (pos->y - prev->y > 0)
        m_sphere_clsn.flags |= SPHCRR_RISING;
    if (hit_floor) {
        m_sphere_clsn.flags |= SPHCRR_FLOOR;
        m_sphere_clsn.set_floor_result(floorHit);
        m_sphere_clsn.flags |= SPHCRR_HIT;
        (dBgPi&)m_sphere_clsn = floorHit;
        commit_floor_hit(onGround);
        floorCommitted = true;
    }
    if (hit_wall) {
        m_sphere_clsn.flags |= SPHCRR_WALL;
        m_sphere_clsn.set_wall_result(wall_hit);
        m_sphere_clsn.flags |= SPHCRR_HIT;
        (dBgPi&)m_sphere_clsn = wall_hit;
    }
    if (m_sphere_clsn.detect_clsn_slot0()) {
        FxVec3* disp = &m_sphere_clsn.disp;
        if ((m_sphere_clsn.flags & SPHCRR_FLOOR) && !floorCommitted)
            commit_floor_hit(onGround);
        if (should_update_pos()) {
            pos->x += disp->x;
            if (should_update_pos_y())
                pos->y += disp->y;
            pos->z += disp->z;
        }
    }
    if (onGround && is_on_ground() == 0)
        set_left_ground_flag();
}

#define V3D(v, p, dy) { s32 _x, _y, _z; _z = (p)->z; _y = (p)->y; _x = (p)->x; _y = _y + (dy); (v).x = _x; (v).y = _y; (v).z = _z; }
#define V3C(v, p) { s32 _x, _y, _z; _z = (p)->z; _y = (p)->y; _x = (p)->x; (v).x = _x; (v).y = _y; (v).z = _z; }

void dBgCh_Actr::update_extra_continous()
{
    bool hit_floor, hit_wall, hit_underside;
    s32 height, was_on_ground;
    bool floorCommitted;
    FxVec3 *pos, *prev;
    dActor_c* actor;

    actor = m_actor;
    pos = &actor->m_pos;
    prev = &actor->m_prev_pos;

    if (is_on_ground() && follows_platform_motion())
        d_bg_s_move_bg_crr_pos(
                m_sphere_clsn.get_floor_result(), pos, m_sphere_clsn.m_motion_ang_ptr, m_ang_ptr
        );

    {
        hit_floor = false;
        dBgPi floorHit;
        hit_wall = false;
        dBgPi wall_hit;
        hit_underside = false;
        dBgPi underside_hit;

        height = m_height;

        FxVec3 start;
        V3D(start, prev, height)
        FxVec3 prev_foot;
        V3C(prev_foot, prev)
        m_raycast_line.set_obj_and_line(prev_foot, start, m_actor);

        if (m_raycast_line.detect_clsn_slot0()) {
            start = m_raycast_line.get_clsn_pos();
            FxVec3 normal;
            m_raycast_line.surface.copy_normal_to(normal);
            start.x = start.x + (normal.x >> 2);
            start.y = start.y + (normal.y >> 2);
            start.z = start.z + (normal.z >> 2);
        }

        FxVec3 centre;
        V3D(centre, pos, height)
        m_raycast_line.set_obj_and_line(start, centre, m_actor);

        if (m_raycast_line.detect_clsn()) {
            FxVec3 hit_normal;
            m_raycast_line.surface.copy_normal_to(hit_normal);
            s32 band = dBgW_Kc::classify_normal_y(hit_normal.y);
            if (band == 1) {
                hit_wall = true;
                m_raycast_line.copy_to(wall_hit);
            } else if (band == DBGCH_NORMAL_UNDERSIDE) {
                hit_underside = true;
                m_raycast_line.copy_to(underside_hit);
            } else if (band == 0) {
                hit_floor = true;
                m_raycast_line.copy_to(floorHit);
            }

            FxVec3 hit_pos = m_raycast_line.get_clsn_pos();
            FxVec3 backed_off;
            backed_off.x = hit_pos.x + (hit_normal.x >> 2);
            backed_off.y = hit_pos.y + (hit_normal.y >> 2);
            backed_off.z = hit_pos.z + (hit_normal.z >> 2);
            FxVec3 down_end;
            down_end.x = backed_off.x;
            down_end.y = backed_off.y - height;
            down_end.z = backed_off.z;
            m_raycast_line.set_obj_and_line(backed_off, down_end, m_actor);

            if (m_raycast_line.detect_clsn()) {
                FxVec3 floor_pos = m_raycast_line.get_clsn_pos();
                FxVec3 floor_normal;
                m_raycast_line.surface.copy_normal_to(floor_normal);
                if (dBgW_Kc::classify_normal_y(floor_normal.y) == 0) {
                    hit_floor = true;
                    m_raycast_line.copy_to(floorHit);
                }
                floor_pos.x = floor_pos.x + (floor_normal.x << 2);
                floor_pos.y = floor_pos.y + (floor_normal.y << 2);
                floor_pos.z = floor_pos.z + (floor_normal.z << 2);
                FxVec3 up_end;
                up_end.x = floor_pos.x;
                up_end.y = floor_pos.y + (height << 1);
                up_end.z = floor_pos.z;
                m_raycast_line.set_obj_and_line(floor_pos, up_end, m_actor);

                if (m_raycast_line.detect_clsn()) {
                    FxVec3 ceiling_pos = m_raycast_line.get_clsn_pos();
                    pos->x = ceiling_pos.x;
                    pos->y = ((ceiling_pos.y + floor_pos.y) >> 1) - height;
                    pos->z = ceiling_pos.z;
                } else {
                    pos->x = floor_pos.x - (floor_normal.x >> 2);
                    pos->y = floor_pos.y - (floor_normal.y >> 2) - (height >> 1);
                    pos->z = floor_pos.z - (floor_normal.z >> 2);
                }
            } else {
                pos->x = hit_pos.x + (hit_normal.x >> 2);
                pos->y = hit_pos.y + (hit_normal.y >> 2) - height;
                pos->z = hit_pos.z + (hit_normal.z >> 2);
            }

            FxVec3 prev_centre;
            V3D(prev_centre, prev, height)
            FxVec3 new_centre;
            V3D(new_centre, pos, height)
            m_raycast_line.set_obj_and_line(prev_centre, new_centre, m_actor);

            if (m_raycast_line.detect_clsn()
                && ((FxVec3*)surface_info_get_normal((int)&m_raycast_line.surface))->y >= 0) {
                FxVec3* hit = &m_raycast_line.line_end;
                pos->x = hit->x;
                pos->y = hit->y;
                pos->z = hit->z;
            }
        }

        was_on_ground = is_on_ground();
        clear_all_ground_flags();
        floorCommitted = false;

        FxVec3 sphere;
        sphere.x = pos->x;
        sphere.y = pos->y;
        sphere.z = pos->z;
        sphere.y = sphere.y + height;
        m_sphere_clsn.set_obj_and_sphere(sphere, m_radius, m_actor);

        m_sphere_clsn.m_max_normal_y = m_max_normal_y;
        if (is_skipping_edge_filter())
            m_sphere_clsn.flags |= DBGCH_SPHERE_SKIP_EDGE_FILTER;
        if (pos->y - prev->y > 0)
            m_sphere_clsn.flags |= SPHCRR_RISING;

        if (hit_floor) {
            m_sphere_clsn.flags |= SPHCRR_FLOOR;
            m_sphere_clsn.set_floor_result(floorHit);
            m_sphere_clsn.flags |= SPHCRR_HIT;
            (dBgPi&)m_sphere_clsn = floorHit;
            commit_floor_hit(was_on_ground);
            floorCommitted = true;
        }
        if (hit_wall) {
            m_sphere_clsn.flags |= SPHCRR_WALL;
            m_sphere_clsn.set_wall_result(wall_hit);
            m_sphere_clsn.flags |= SPHCRR_HIT;
            (dBgPi&)m_sphere_clsn = wall_hit;
        }
        if (hit_underside) {
            m_sphere_clsn.flags |= SPHCRR_UNDERSIDE;
            m_sphere_clsn.set_under_result(underside_hit);
            m_sphere_clsn.flags |= SPHCRR_HIT;
            (dBgPi&)m_sphere_clsn = underside_hit;
        }

        if (m_sphere_clsn.detect_clsn()) {
            FxVec3* disp = &m_sphere_clsn.disp;
            if ((m_sphere_clsn.flags & SPHCRR_FLOOR) && !floorCommitted) {
                commit_floor_hit(was_on_ground);
                floorCommitted = true;
            }
            pos->x = pos->x + disp->x;
            if (should_update_pos_y())
                pos->y = pos->y + disp->y;
            pos->z = pos->z + disp->z;

            if (is_snapping_to_surface()) {
                FxVec3 top;
                V3D(top, pos, (height << 1))
                FxVec3 foot;
                V3C(foot, pos)
                m_raycast_line.set_obj_and_line(top, foot, m_actor);
                if (m_raycast_line.detect_clsn()) {
                    FxVec3* hit = &m_raycast_line.line_end;
                    FxVec3* normal = (FxVec3*)surface_info_get_normal((int)&m_raycast_line.surface);
                    pos->x = hit->x + (normal->x >> 2);
                    pos->y = hit->y + (normal->y >> 2);
                    pos->z = hit->z + (normal->z >> 2);
                }
            }

            s32 flags = m_sphere_clsn.flags;
            if (!(flags & SPHCRR_FLOOR) && (flags & SPHCRR_WALL)) {
                dBgPi wall_result(*m_sphere_clsn.get_wall_result());

                if (((FxVec3*)surface_info_get_normal((int)&wall_result.surface))->y >= 0) {
                    FxVec3 top;
                    V3D(top, pos, (height << 1))
                    FxVec3 foot;
                    V3C(foot, pos)
                    m_raycast_line.set_obj_and_line(top, foot, m_actor);
                    if (m_raycast_line.detect_clsn()) {
                        FxVec3* hit = &m_raycast_line.line_end;
                        FxVec3* normal = (FxVec3*)surface_info_get_normal((int)&m_raycast_line.surface);
                        pos->x = hit->x + (normal->x >> 2);
                        pos->y = hit->y + (normal->y >> 2);
                        pos->z = hit->z + (normal->z >> 2);
                        s32 band = dBgW_Kc::classify_normal_y(normal->y);
                        if (band == 1 && !(m_sphere_clsn.flags & SPHCRR_WALL)) {
                            const dBgPi& line_hit = m_raycast_line;
                            m_sphere_clsn.flags |= SPHCRR_WALL;
                            m_sphere_clsn.set_wall_result(line_hit);
                            m_sphere_clsn.flags |= SPHCRR_HIT;
                            (dBgPi&)m_sphere_clsn = line_hit;
                        } else if (band == 0 && !(m_sphere_clsn.flags & SPHCRR_FLOOR)) {
                            const dBgPi& line_hit = m_raycast_line;
                            m_sphere_clsn.flags |= SPHCRR_FLOOR;
                            m_sphere_clsn.set_floor_result(line_hit);
                            m_sphere_clsn.flags |= SPHCRR_HIT;
                            (dBgPi&)m_sphere_clsn = line_hit;
                            if (!floorCommitted)
                                commit_floor_hit(was_on_ground);
                        } else if (band == DBGCH_NORMAL_UNDERSIDE
                                   && !(m_sphere_clsn.flags & SPHCRR_UNDERSIDE)) {
                            const dBgPi& line_hit = m_raycast_line;
                            m_sphere_clsn.flags |= SPHCRR_UNDERSIDE;
                            m_sphere_clsn.set_under_result(line_hit);
                            m_sphere_clsn.flags |= SPHCRR_HIT;
                            (dBgPi&)m_sphere_clsn = line_hit;
                        }
                    }
                } else {
                    s32 twice_height = height << 1;
                    FxVec3 foot;
                    V3C(foot, pos)
                    FxVec3 top;
                    V3D(top, pos, (height << 1))
                    m_raycast_line.set_obj_and_line(foot, top, m_actor);
                    if (m_raycast_line.detect_clsn()) {
                        FxVec3* hit = &m_raycast_line.line_end;
                        FxVec3* normal = (FxVec3*)surface_info_get_normal((int)&m_raycast_line.surface);
                        pos->x = hit->x + (normal->x >> 2);
                        pos->y = hit->y + (normal->y >> 2) - twice_height;
                        pos->z = hit->z + (normal->z >> 2);
                    }
                }
            } else if (m_sphere_clsn.m_push_out_min.y <= -height) {
                FxVec3 prev_centre;
                V3D(prev_centre, prev, height)
                FxVec3 new_centre;
                V3D(new_centre, pos, height)
                m_raycast_line.set_obj_and_line(prev_centre, new_centre, m_actor);
                if (m_raycast_line.detect_clsn_slot0()) {
                    FxVec3* hit = &m_raycast_line.line_end;
                    FxVec3* normal = (FxVec3*)surface_info_get_normal((int)&m_raycast_line.surface);
                    pos->x = hit->x + (normal->x >> 2);
                    pos->y = hit->y + (normal->y >> 2);
                    pos->z = hit->z + (normal->z >> 2);
                }
            }
        }

        if (was_on_ground && !is_on_ground())
            set_left_ground_flag();
    }
}

void dBgCh_Actr::reset_sphere_query()
{
    m_sphere_clsn.reset_query();
}

void d_bg_ch_actr_set_actor_pos(dBgCh_Actr* self, const FxVec3* src)
{
    dActor_c* base = self->m_actor;
    struct FxVec3* d1 = &base->m_pos;
    d1->x = src->x;
    d1->y = src->y;
    d1->z = src->z;
    struct FxVec3* prev_pos = &base->m_prev_pos;
    prev_pos->x = src->x;
    prev_pos->y = src->y;
    prev_pos->z = src->z;
}

void dBgCh_Actr::start_detecting_water()
{
    m_raycast_line.start_detecting_water();
    m_sphere_clsn.start_detecting_water();
}

void dBgCh_Actr::stop_detecting_water()
{
    m_raycast_line.stop_detecting_water();
    m_sphere_clsn.stop_detecting_water();
}

void dBgCh_Actr::start_ignoring_vanish_surfaces()
{
    m_raycast_line.start_ignoring_vanish_surfaces();
    m_sphere_clsn.start_ignoring_vanish_surfaces();
}

void dBgCh_Actr::stop_ignoring_vanish_surfaces()
{
    m_raycast_line.stop_ignoring_vanish_surfaces();
    m_sphere_clsn.stop_ignoring_vanish_surfaces();
}

void dBgCh_Actr::start_ignoring_type14_walls()
{
    m_raycast_line.start_ignoring_type14_walls();
    m_sphere_clsn.start_ignoring_type14_walls();
}

void dBgCh_Actr::stop_ignoring_type14_walls()
{
    m_raycast_line.stop_ignoring_type14_walls();
    m_sphere_clsn.stop_ignoring_type14_walls();
}

void d_bg_ch_actr_set_max_normal_y(dBgCh_Actr* self, fx32 max_normal_y)
{
    self->m_max_normal_y = max_normal_y;
}

void dBgCh_Actr::start_skipping_edge_filter()
{
    m_flags |= DBGCH_ACTR_SKIP_EDGE_FILTER;
}

void dBgCh_Actr::stop_skipping_edge_filter()
{
    m_flags &= ~DBGCH_ACTR_SKIP_EDGE_FILTER;
}

int dBgCh_Actr::is_skipping_edge_filter()
{
    return m_flags & DBGCH_ACTR_SKIP_EDGE_FILTER;
}

void dBgCh_Actr::clear_all_ground_flags()
{
    m_flags &= ~BGCH_ACTR_GROUND_FLAGS;
}

void dBgCh_Actr::set_just_hit_ground_flag()
{
    m_flags |= BGCH_ACTR_JUST_HIT_GROUND;
}

void dBgCh_Actr::clear_just_hit_ground_flag()
{
    m_flags &= ~BGCH_ACTR_JUST_HIT_GROUND;
}

s32 dBgCh_Actr::just_hit_ground() const
{
    return m_flags & BGCH_ACTR_JUST_HIT_GROUND;
}

void dBgCh_Actr::set_ground_flag()
{
    m_flags |= BGCH_ACTR_ON_GROUND;
}

void dBgCh_Actr::clear_ground_flag()
{
    m_flags &= ~BGCH_ACTR_ON_GROUND;
}

s32 dBgCh_Actr::is_on_ground() const
{
    return m_flags & BGCH_ACTR_ON_GROUND;
}

void dBgCh_Actr::set_left_ground_flag()
{
    m_flags |= BGCH_ACTR_LEFT_GROUND;
}

int dBgCh_Actr::test_left_ground_flag()
{
    return m_flags & BGCH_ACTR_LEFT_GROUND;
}

void dBgCh_Actr::set_lim_mov_flag()
{
    m_flags |= BGCH_ACTR_LIMITED_MOVEMENT;
}

void dBgCh_Actr::clear_lim_mov_flag()
{
    m_flags &= ~BGCH_ACTR_LIMITED_MOVEMENT;
}

s32 dBgCh_Actr::get_lim_mov_flag() const
{
    return m_flags & BGCH_ACTR_LIMITED_MOVEMENT;
}

void dBgCh_Actr::set_radius(fx32 radius)
{
    m_radius = radius;
}

void dBgCh_Actr::set_height(fx32 height)
{
    m_height = height;
}

dBgPi* dBgCh_Actr::get_sphere_result()
{
    return &m_sphere_clsn;
}

dBgPi* dBgCh_Actr::get_floor_result() const
{
    return const_cast<dBgCh_SphCrr&>(m_sphere_clsn).get_floor_result();
}

dBgPi* dBgCh_Actr::get_wall_result() const
{
    return const_cast<dBgCh_SphCrr&>(m_sphere_clsn).get_wall_result();
}

extern "C" void* d_bg_ch_actr_get_under_result(void* p)
{
    return ((dBgCh_Actr*)p)->m_sphere_clsn.get_under_result();
}

void d_bg_ch_actr_set_wall_rejection_half_extent(int* p, int v)
{
    p[67] = v;
}

extern "C" int d_bg_ch_actr_is_on_ceiling(dBgCh_Actr* clsn)
{
    return clsn->m_sphere_clsn.flags & SPHCRR_UNDERSIDE;
}

s32 dBgCh_Actr::is_on_wall() const
{
    return m_sphere_clsn.flags & SPHCRR_WALL;
}

s32 dBgCh_Actr::hit_anything() const
{
    return m_sphere_clsn.flags & SPHCRR_HIT;
}

s32 dBgCh_Actr::touches_water() const
{
    return clps_is_water((int*)&m_sphere_clsn.surface);
}

void dBgCh_Actr::start_snapping_to_surface()
{
    m_flags |= DBGCH_ACTR_SNAP_TO_SURFACE;
}

void dBgCh_Actr::stop_snapping_to_surface()
{
    m_flags &= ~DBGCH_ACTR_SNAP_TO_SURFACE;
}

int dBgCh_Actr::is_snapping_to_surface()
{
    return m_flags & DBGCH_ACTR_SNAP_TO_SURFACE;
}

void dBgCh_Actr::stop_ignoring_platform_motion()
{
    m_flags &= ~DBGCH_ACTR_IGNORE_PLATFORM_MOTION;
}

void dBgCh_Actr::start_ignoring_platform_motion()
{
    m_flags |= DBGCH_ACTR_IGNORE_PLATFORM_MOTION;
}

int dBgCh_Actr::follows_platform_motion()
{
    return (m_flags & DBGCH_ACTR_IGNORE_PLATFORM_MOTION) == 0;
}

void dBgCh_Actr::set_no_update_pos_y_flag()
{
    m_flags |= BGCH_ACTR_NO_UPDATE_POS_Y;
}

s32 dBgCh_Actr::should_update_pos_y() const
{
    return (m_flags & BGCH_ACTR_NO_UPDATE_POS_Y) == 0;
}

s32 dBgCh_Actr::should_update_pos() const
{
    return (m_flags & BGCH_ACTR_NO_UPDATE_POS) == 0;
}

void dBgCh_Actr::set_water_track_flag()
{
    m_flags |= BGCH_ACTR_WATER_TRACK;
}

int dBgCh_Actr::is_water_track_flag_clear()
{
    return (m_flags & BGCH_ACTR_WATER_TRACK) == 0;
}
