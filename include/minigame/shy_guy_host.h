#ifndef HEYHO_H
#define HEYHO_H

#include "base_types.h"
#include "engine/model/model_animated.h"

struct ShyGuyRange {
    s32 left;
    s32 right;
    s32 bottom;
    s32 top;
};

struct ShyGuyPath {
    s32 base_size;
    VecFx32 start_vel;
    ShyGuyRange range;
    VecFx32 goal;
    s32 move_kind;
};

struct HostShyGuy {
    HostShyGuy();
    ~HostShyGuy();

    int load_resources();
    void start_motion_fly_in(const ShyGuyPath*);
    void motion_fly_in();
    void start_motion_regroup(const ShyGuyPath*);
    void motion_regroup();
    void react();
    void motion_leave();
    void start_motion_hover();
    void motion_hover();
    void start_motion_patrol_bob();
    void motion_patrol_bob();
    void start_motion_bob_vertical();
    void motion_bob_vertical();
    void start_motion_bounce_near();
    void motion_bounce_near();
    void start_motion_v_shape();
    void motion_v_shape();
    void start_motion_bounce_in_range();
    void motion_bounce_in_range();
    void start_motion_diagonal();
    void motion_diagonal();
    void start_motion_diagonal_mirror();
    void motion_diagonal_mirror();
    void start_motion_circle_upper();
    void motion_circle_upper();
    void start_motion_circle_lower();
    void motion_circle_lower();
    void start_motion_chase();
    void motion_chase();
    void start_motion_hit_spin();
    void motion_hit_spin();
    void settle();
    void set_idle();
    void run_idle();
    void refresh_frame();
    void draw_self();
    void update_matrix();
    void check_hit_b();
    void check_hit_a();
    int is_chasing();

    ShyGuyPath m_path;
    void (HostShyGuy::*m_motion)();
    dExtAnmModel_c m_anm_model;
    FxVec3 m_pos;
    FxVec3 m_vel;
    FxVec3 m_waypoint;

    u8 pad_c0[0xc];
    FxVec3 m_scale;
    s32 m_size;
    s32 m_speed;
    s32 m_separated;
    u8 pad_e4[0x2];
    s16 m_lean;
    u8 pad_e8[0x2];
    s16 m_phase;
    s16 m_delay;
    u8 pad_ee[0x2];
};

typedef char HeyhoPathSizeMustBe0x30[sizeof(ShyGuyPath) == 0x30 ? 1 : -1];
typedef char HeyhoSizeMustBe0xf0[sizeof(HostShyGuy) == 0xf0 ? 1 : -1];

#endif
