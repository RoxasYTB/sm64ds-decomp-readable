#ifndef DAJANGO_C_H
#define DAJANGO_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_blended.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/path/path_cursor.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"

struct daJango_c : dEnemyBase_c {
    dCcAc_c           md_cc_ac_c1;
    dCcAc_c           md_cc_ac_c2;
    dBgCh_Actr                 m_with_mesh_clsn;
    dExtBlendAnmModel_c m_blend_anm_model;
    dExtShadowModel_c                  m_shadow_model;

    Matrix4x3 m_shadow_mat;

    Matrix4x3 m_held_mat;

    void                        *m_state;

    Vector3 m_path_node_pos;

    s32 m_state_param;

    s32 m_leave_delay;

    u16                          m_timer;

    u8 m_rise_to_far_node;

    u8                           m_hit_player;

    u8                           m_silver_star_flag;
    u8  pad_449[0x1];

    s16                          m_target_angle_y;
    s32                          m_held_actor_id;

    Vector3 m_held_pos;
    u8  pad_45c[0x4];

    s32 m_path_pick_tick;
    s32                          mPathId;

    s32                          m_carried_item;

    s32                          m_held_item_param;

    s32                          m_path_node_count;
    s32                          m_path_node_index;
    u8  pad_478[0xc];
    Vector3 m_spawn_pos;

    virtual ~daJango_c() {}

    virtual s32   on_aimed_at_with_egg();

    int Behavior();
    int cleanup_resources();
    int init_resources();
    void on_pending_destroy();
    int Render();

    void update_circle_velocity();
    int change_target();
    int handle_cylinder_hit();
    int update_rise_state();
    int enter_rise_state();
    int update_hurt_state();
    int enter_hurt_state();
    int enter_swoop_state();
    int update_swoop_state();
    int update_circle_state();
    int enter_circle_state();
    int update_fly_path_state();
    int enter_fly_path_state();
    int change_state(void *p);
    void update_model_and_shadow();
};

typedef char KleptoSizeMustBe0x490[sizeof(daJango_c) == 0x490 ? 1 : -1];

#endif
