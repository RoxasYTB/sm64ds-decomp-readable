#ifndef DAMENBO_C_H
#define DAMENBO_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/collision/terrain_query_actor.h"

struct daMenbo_c : dEnemyBase_c {
    typedef int (daMenbo_c::*state_fn)();

    dCcAcPos_c    md_cc_ac_pos_c;
    dBgCh_Actr                 m_with_mesh_clsn;
    dExtAnmModel_c m_anm_model;
    state_fn *m_state;

    Vector3 m_anchor_pos;

    u32 m_ripple_particles[4];

    s32 m_anim_loops;

    u16 m_turn_timer;

    u16 m_speed_hold_timer;

    u16 m_wander_timer;
    s16 m_target_angle_y;

    u8 m_on_water;

    u8 m_chase_latch;
    u8 m_far_latch;
    u8 m_wall_latch;
    u8 m_probe_latch;

    u8 m_death_tumble;
    u8  pad_3a2[0x2];

    s32 m_anim_speed;

    s32 m_floor_y;

    s32 m_surface_y;

    virtual ~daMenbo_c();

    virtual s32   on_yoshi_try_eat();
    virtual void on_turn_into_egg(daPly_c &player);
    virtual s32   on_aimed_at_with_egg();

    int Behavior();
    int cleanup_resources();
    int init_resources();
    void on_pending_destroy();
    int Render();
    void update_leg_ripples();
    void handle_contact();
    void update_surface_y();
    int update_chase_target();

    int st_idle_main();
    int st_idle_init();
    int st_patrol_main();
    int st_patrol_init();
    int st_water_rest_main();
    int st_water_rest_init();
    int st_water_chase_main();
    int st_water_chase_init();
    int set_state(state_fn *state);
    void update_model_matrix();
};

typedef char DaMenboCSizeMustBe0x3b0[sizeof(daMenbo_c) == 0x3b0 ? 1 : -1];

#endif
