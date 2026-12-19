#ifndef DBGW_H
#define DBGW_H

#define NUM_MESH_COLLIDERS          24
#define BGW_CLIP_RADIUS_FROM_OWNER  (-0x1000)
#define BGW_HIT_FLOOR 0x1
#define BGW_HIT_WALL  0x2
#define BGW_HIT_UNDER 0x4

#include "base_types.h"

struct dActor_c;
struct dBgPi;
struct dBgCh_Gnd;
struct dBgCh_Lin;
struct dBgCh_SphCrr;
struct SurfaceInfo;

#ifndef VECTOR3_16_DEFINED
#define VECTOR3_16_DEFINED
struct Vector316 { s16 x, y, z; };
#endif

#include "engine/heap/memory_api.h"

struct dBgW;

typedef void (*BeforeClsnCallback)(dBgW &self, dActor_c *actor, dBgPi &res, Vector3 &pos,
                                   Vector316 *motion_ang, Vector316 *ang);

typedef void (*StoodOnCallback)(dBgW *, dActor_c *, dActor_c *);

struct dBgW {
    dActor_c *owner;
    s32 owner_unique_id;

    fx32 clip_radius;
    fx32 clip_offset_y;
    u8 slot_idx;
    u8 pad_15[3];
    BeforeClsnCallback before_clsn_callback;

    StoodOnCallback stood_on_callback;

    virtual ~dBgW();
    virtual void virtual08();
    virtual void get_surface_info(s16 tri_id, SurfaceInfo &res) = 0;
    virtual void get_normal(s16 tri_id, Vector3 &res) = 0;
    virtual void get_triangle_origin(s16 tri_id, Vector3 &res) = 0;
    virtual int detect_clsn(dBgCh_Gnd &ray);
    virtual int detect_clsn(dBgCh_Lin &ray);
    virtual int detect_clsn(dBgCh_SphCrr &sphere);
    virtual void before_clsn(dBgPi &res, dActor_c *actor, Vector3 &pos,
                            Vector316 *motion_ang, Vector316 *ang);
    virtual int transform_pos(const Vector3 &pos, Vector3 &res);
    virtual s16 get_angular_vel_y();
    virtual void get_velocity(Vector3 &res);

    dBgW();

    int Enable(dActor_c *actor);
    int disable();
    int is_enabled();

    void Reset();
    void set_actor(dActor_c *);
    dActor_c *get_actor() const;
    s32 get_actor_unique_id() const;
    int get_slot_index() const;
    void set_slot_index(int);
    void clear_slot_index();
    void set_clip_radius(fx32);
    fx32 get_clip_radius() const;
    void set_clip_offset_y(fx32);
    fx32 get_clip_offset_y() const;
    void set_before_clsn_callback(BeforeClsnCallback);
    BeforeClsnCallback get_before_clsn_callback() const;
    void set_stood_on_callback(StoodOnCallback);
    StoodOnCallback get_stood_on_callback() const;

    static void update_pos_and_angs(dBgW &clsn, dActor_c *clsn_actor,
                                 dBgPi &res, Vector3 &pos,
                                 Vector316 *motion_ang, Vector316 *ang);
    static void update_pos_with_velocity(dBgW &clsn, dActor_c *clsn_actor,
                                      dBgPi &res, Vector3 &pos,
                                      Vector316 *motion_ang, Vector316 *ang);
    static void update_pos_with_transform(dBgW &clsn, dActor_c *clsn_actor,
                                       dBgPi &res, Vector3 &pos,
                                       Vector316 *motion_ang, Vector316 *ang);
    static void update_angs_with_angular_vel_y(dBgW &clsn, dActor_c *clsn_actor,
                                          dBgPi &res, Vector3 &pos,
                                          Vector316 *motion_ang, Vector316 *ang);
};

extern "C" dBgW *g_active_mesh_colliders[];

typedef char DBgWSizeMustBe0x20[sizeof(dBgW) == 0x20 ? 1 : -1];

#endif
