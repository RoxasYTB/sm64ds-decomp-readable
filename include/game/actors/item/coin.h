#ifndef DACOIN_C_H
#define DACOIN_C_H

#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/model/model_common.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/math/matrix_types.h"

struct daStarBase_c;

struct daCoin_c : dActor_c {
    s32 m_puzzle_manager_id;

    dExtCommonModel_c m_common_model1;

    dExtCommonModel_c m_common_model2;

    dExtShadowModel_c m_shadow_model;

    dCcAc_c md_cc_c;

    dBgCh_Actr m_with_mesh_clsn;
    Matrix4x3 m_shadow_mat;
    s32 m_floor_pos_y;

    dActor_c *m_follow_target;
    s32 m_coin_type;
    s32 m_behavior_type;
    u16 m_disappear_timer;
    u8  m_no_clsn_timer;

    u8  m_spawn_filter;
    s8  m_track_star_id;
    u8  pad_3ad[0x1];

    u8  m_coin_flags;

    u8  m_block_scanned;
    u8  m_in_brick_block;

    virtual ~daCoin_c();

    virtual s32  init_resources();
    virtual s32  cleanup_resources();
    virtual s32  Behavior();
    virtual s32  Render();
    virtual s32  on_yoshi_try_eat();
    virtual void on_turn_into_egg(daPly_c &player);

    void link_to_block();
    int kill_if_collected();
    void ProbeFloor();
    int check_in_yoshi_mouth();
    daStarBase_c *find_star_marker();
    void bounce_off_wall();
    void Step();
    void update_model_matrix();
    void collect_blue_coin(daPly_c *player);
    void collect_red_coin(daPly_c *player);
    void collect_yellow_coin(daPly_c *player);
    int check_player_hit();
    void state_follow_target();
    void state_launch_near_player();
    void state_slide_away_from_mario();
    void state_bounce();
    void state_rest();
    void StateIdle();
    void state_drop();
};

typedef char DaCoinCSizeMustBe0x3b4[sizeof(daCoin_c) == 0x3b4 ? 1 : -1];

#endif
