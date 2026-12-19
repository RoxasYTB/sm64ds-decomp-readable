#ifndef DBGCH_SPHCRR_H
#define DBGCH_SPHCRR_H

#define SPHCRR_HIT         0x01
#define SPHCRR_FLOOR       0x04
#define SPHCRR_WALL        0x08
#define SPHCRR_UNDERSIDE   0x10
#define SPHCRR_RISING      0x20
#define SPHCRR_WATER_TRACK 0x40
#include "base_types.h"
#include "engine/collision/surface_hit.h"

#include "engine/collision/terrain_query.h"
#include "engine/collision/geometry_sphere.h"

struct dActor_c;
struct Vector316;

struct dBgCh_SphCrr : dBgCh, dBgPi, dM3dGSph {
    Vector3 disp;

    Vector3 m_push_out_min;
    Vector3 m_push_out_max;

    u8 flags;
    u8 pad_071[0x3];
    dBgPi m_clsn_result1;
    dBgPi m_clsn_result2;
    dBgPi m_clsn_result3;

    s32 m_wall_reject_half_extent;
    u8 pad_0f0[0xc];

    Vector3 m_floor_normal;

    s32 m_max_normal_y;
    Vector316 *m_motion_ang_ptr; 

    virtual ~dBgCh_SphCrr();

    dBgCh_SphCrr();

    void set_floor_result(const dBgPi &result);
    void set_obj_and_sphere(const Vector3 &pos, fx32 radius, dActor_c *actor);
    int detect_clsn();

    dBgPi *get_floor_result();
    dBgPi *get_wall_result();
    dBgPi *get_under_result();
    void set_wall_result(const dBgPi &result);
    void set_under_result(const dBgPi &result);

    void reset_displacement();
    void expand_push_out_bounds(s32 minX, s32 minY, s32 min_z, s32 maxX, s32 maxY, s32 max_z);
    void get_push_out_bounds(Vector3 *out_min, Vector3 *out_max);
    void update_displacement();

    void set_floor_normal(const s32 *normal);
    void set_floor_collider(int i, int clsn_id, dActor_c *owner, dBgW *collider);
    void record_floor_hit(int tri_id, SurfaceInfo *src);
    void set_wall_collider(int i, int clsn_id, dActor_c *owner, dBgW *collider);
    void record_wall_hit(int tri_id, SurfaceInfo *src);
    void set_under_collider(int i, int clsn_id, dActor_c *owner, dBgW *collider);
    void record_under_hit(int tri_id, SurfaceInfo *src);

    void set_query_flags(u8 flags_);
    void reset_query();
    int detect_clsn_except_slot0();
    int detect_clsn_slot0();
};

typedef char DBgChSphCrrSizeMustBe0x110[
    sizeof(dBgCh_SphCrr) == 0x110 ? 1 : -1];

#endif
