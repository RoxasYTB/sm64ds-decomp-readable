#ifndef DAFPKN_C_H
#define DAFPKN_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_simple.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/collision/terrain_query_actor.h"

struct daFPkn_c : dEnemyBase_c {
    dExtAnmModel_c m_anm_model;
    dCcAc_c           md_cc_ac_c;
    dCcAcPos_c    md_cc_ac_pos_c;
    s32                          m_respawn_mode;
    s32                          m_state;
    s32                          m_group_leader_id;

    s32                          m_marked_member_id;
    Vector3                      m_clsn_offset;
    s32                          m_scale;
    s32                          m_clsn_radius_factor;
    s32                          m_clsn_height_factor;
    s32                          m_max_scale;
    s32                          m_scale_rate;
    s16                          m_spin_speed;
    u8                           m_group_alive_count;
    u8                           m_group_defeated_count;
    u8                           m_emerged;
    u8                           m_spin_count;
    u8                           m_suppress_death_reward;
    u8                           mStarID;
    u8                           m_alive;
    s8                           m_star_marker_idx;
    u8  pad_222[0x2];
    s32                          m_particle_handle1;
    s32                          m_particle_handle2;

    virtual ~daFPkn_c();

    virtual s32   on_yoshi_try_eat();
    virtual void on_turn_into_egg(daPly_c &player);
    virtual s32   on_aimed_at_with_egg();

    int Behavior();
    int cleanup_resources();
    int init_resources();
    int Render();

    void spawn_death_smoke();
    void spawn_death_burst();
    void on_group_member_defeated();
    void update_clsn_offset();
    void check_clsn_hits();
    void state_grow();
    void state_spit();
    void state_wait();
    int  state_init();
};

typedef char DaFPknCSizeMustBe0x22c[sizeof(daFPkn_c) == 0x22c ? 1 : -1];

#endif
