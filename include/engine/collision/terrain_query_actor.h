#ifndef DBGCH_ACTR_H
#define DBGCH_ACTR_H

#define BGCH_ACTR_ON_GROUND        0x0010
#define BGCH_ACTR_JUST_HIT_GROUND  0x0020
#define BGCH_ACTR_LEFT_GROUND      0x0040
#define BGCH_ACTR_GROUND_FLAGS     0x0070
#define BGCH_ACTR_LIMITED_MOVEMENT 0x0080
#define BGCH_ACTR_GROUND_NORMAL    0x0100
#define BGCH_ACTR_NO_UPDATE_POS_Y  0x1000
#define BGCH_ACTR_NO_UPDATE_POS    0x2000
#define BGCH_ACTR_WATER_TRACK      0x4000

#include "base_types.h"
#include "engine/collision/terrain_query.h"

struct dActor_c;

#include "engine/collision/terrain_query_sphere.h"
#include "engine/collision/terrain_query_ray.h"

struct dActor_c;

struct Vector316;

struct dBgCh_Actr : dBgCh {
    u32 m_flags;
    dActor_c* m_actor;
    fx32 m_radius;
    fx32 m_height;

    dBgCh_SphCrr m_sphere_clsn;
    Vector316* m_ang_ptr;
    dBgCh_Lin m_raycast_line;
    FxVec3 m_ground_normal;

    fx32 m_max_normal_y;

    virtual ~dBgCh_Actr();

    dBgCh_Actr();

    void init(dActor_c* actor, fx32 radius, fx32 height, Vector316* a, Vector316* b);
    void clear_all_ground_flags();
    void clear_ground_flag();
    void clear_just_hit_ground_flag();
    void clear_lim_mov_flag();
    void set_ground_flag();
    void set_lim_mov_flag();

    void start_detecting_water();
    void stop_detecting_water();
    void update_continuous();
    void update_continuous_no_lava();
    void update_extra_continous();
    void update_discrete_no_lava();
    void update_discrete_no_lava_2();
    void update_continuous_except_slot0();
    void commit_floor_hit(s32);
    void reset_sphere_query();

    int is_skipping_edge_filter();
    void start_skipping_edge_filter();
    void stop_skipping_edge_filter();
    int is_snapping_to_surface();
    void start_snapping_to_surface();
    void stop_snapping_to_surface();
    int follows_platform_motion();
    void start_ignoring_platform_motion();
    void stop_ignoring_platform_motion();
    void set_no_update_pos_y_flag();
    void set_water_track_flag();
    int is_water_track_flag_clear();
    void set_left_ground_flag();
    int test_left_ground_flag();
    void set_just_hit_ground_flag();
    dBgPi* get_sphere_result();
    void set_radius(fx32);
    void set_height(fx32);
    void start_ignoring_vanish_surfaces();
    void stop_ignoring_vanish_surfaces();
    void start_ignoring_type14_walls();
    void stop_ignoring_type14_walls();

    s32 hit_anything() const;
    s32 is_on_wall() const;
    s32 get_lim_mov_flag() const;
    s32 is_on_ground() const;
    s32 just_hit_ground() const;
    s32 should_update_pos() const;
    s32 should_update_pos_y() const;

    dBgPi* get_floor_result() const;
    dBgPi* get_wall_result() const;
    s32 touches_water() const;
    void snap_to_ground_on_landing();
    void update_discrete_no_lava2_veneer();
};

typedef char DBgChActrSizeMustBe0x1bc[sizeof(dBgCh_Actr) == 0x1bc ? 1 : -1];

extern "C" {
void d_bg_ch_actr_update_continuous_veneer(dBgCh_Actr*);
void d_bg_ch_actr_update_continuous_no_lava_veneer(dBgCh_Actr*);
void d_bg_ch_actr_update_extra_continous_veneer(dBgCh_Actr*);
void d_bg_ch_actr_update_discrete_no_lava_veneer(dBgCh_Actr*);
}

void d_bg_ch_actr_latch_ground_normal(dBgCh_Actr*);

#endif
