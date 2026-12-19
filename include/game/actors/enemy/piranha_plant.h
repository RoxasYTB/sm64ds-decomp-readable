#ifndef DAPKN_C_H
#define DAPKN_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_simple.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/collision/terrain_query_actor.h"

struct daPkn_c : dEnemyBase_c {
    dExtAnmModel_c m_anm_model;
    dExtSimpleModel_c m_model;
    dBgCh_Actr      m_with_mesh_clsn;
    dCcAc_c         md_cc_ac_c1;
    dCcAc_c         md_cc_ac_c2;
    dCcAcPos_c      md_cc_ac_pos_c;
    Vector3 m_bubble_scale;
    Vector3         m_bubble_pos;
    Vector3         m_head_clsn_offset;
    Vector3         m_home_pos;
    s32             m_state;
    u8              m_clsn_enabled;
    u8              m_sub_sound_faded_out;
    u8              pad_45e[0x2];
    daPly_c *m_closest_player;
    s32             m_player_dist;
    s16             m_target_angle_y;
    u8              pad_46a[0x2];
    s32 m_player_airborne;
    s32             m_particle_handle;
    s32             m_particle_handle2;
    s32             m_loop_sound_handle;

    virtual ~daPkn_c() {}

    virtual s32   on_aimed_at_with_egg();

    int Behavior();
    int cleanup_resources();
    int init_resources();
    void on_pending_destroy();
    int Render();

    void state_wait();
    void state_sleep();
    void state_bite();
    void state_wake();
    void state_doze();
    void state_die();
    void state_shrink();
    void state_gone();
    void state_regrow();

    void die();
    void enter_lunge(int frame);
    void update_pose();
    int  check_hits();
    int  player_moving_fast();
    void track_closest_player();
};

typedef char DaPknCSizeMustBe0x47c[sizeof(daPkn_c) == 0x47c ? 1 : -1];

#endif
