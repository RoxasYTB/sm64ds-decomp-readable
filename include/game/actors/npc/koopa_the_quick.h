#ifndef DARNK_C_H
#define DARNK_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/path/path_cursor.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"

struct daPly_c;

struct daRNk_c : dEnemyBase_c {
    dCcAc_c         md_cc_ac_c;
    dBgCh_Actr      m_with_mesh_clsn;
    dExtAnmModel_c m_anm_model;
    dExtShadowModel_c     m_shadow_model;
    s32             m_state;

    u8              m_step;
    u8  pad_391[0x3];

    s32             m_flag_id;
    daPly_c *m_player;

    Vector3         m_spawn_pos;

    s16             m_target_angle_y;
    s16             m_unused_angle;

    u8              m_has_player_used_cannon;

    u8              m_path_pt_to_jump_at1;
    u8              m_path_pt_to_jump_at2;

    u8              m_player_won;

    s8              m_tracked_star;
    u8              mStarID;

    u8              m_footstep_done;

    u8              m_restart_talk;
    u8              m_has_finished;
    u8              m_is_racing;
    u8              m_is_talking_to_mario;
    u8  pad_3b7[0x1];
    s32             m_num_path_pts;

    s32             m_cur_path_pt;

    Vector3         m_prev_path_pt;
    Vector3         m_path_target;
    PathPtr         m_path_ptr;

    virtual ~daRNk_c() {}

    int Behavior();
    int cleanup_resources();
    int init_resources();
    int Render();

    void play_footsteps();
    void begin_jump();
    int detect_bowling_ball();
    int follow_path();
    void state_after_race();
    void state_stop();
    void state_decelerate();
    void state_race();
    void state_show_init_text();
    void state_wait_before_race();
    void update_model_and_shadow();

    enum State {
        STATE_WAIT_FOR_PLAYER = 0,
        STATE_OFFER_RACE = 1,
        STATE_RACE = 2,
        STATE_PULL_UP = 3,
        STATE_STOP = 4,
        STATE_POST_RACE_TALK = 5
    };
};

typedef char DaRNkCSizeMustBe0x3e0[sizeof(daRNk_c) == 0x3e0 ? 1 : -1];

#endif
