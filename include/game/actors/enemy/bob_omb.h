#ifndef DABMB_C_H
#define DABMB_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/model/model_shadow.h"
#include "engine/model/model_texture_srt.h"
#include "engine/collision/terrain_query_actor.h"

struct daBmb_c : dEnemyBase_c {
    dCcAc_c           md_cc_c;
    dBgCh_Actr                 m_with_mesh_clsn;
    dExtAnmModel_c m_anm_model;
    dExtShadowModel_c                  m_shadow_model;

    daPly_c *m_chase_player;

    daPly_c *m_carrier;

    Matrix4x3 m_matrix;
    Vector3 m_home_pos;
    s32                          m_carry_off[3];

    s32                          m_state;

    s32 m_hurt_damage;
    u32                          m_fuse_sound;
    u16                          m_turn_timer;
    u16                          m_fuse;

    u16                          m_notice_angle;

    s16 m_target_ang_y;
    s16 m_home_angle_y;
    u8                           m_turn_count;
    u8                           m_should_render;
    u8                           m_unused_state;
    u8                           m_variant;

    u8 m_detonate;
    u8                           pad_3f7;
    u32                          m_carry_particle;
    u32                          m_fuse_particle;

    virtual ~daBmb_c() {}

    virtual s32   on_yoshi_try_eat();
    virtual void on_turn_into_egg(daPly_c &player);
    virtual s32   on_aimed_at_with_egg();

    int Behavior();
    int cleanup_resources();
    int init_resources();
    int Render();

    void State0();
    void State1();
    void State3();
    int  State4();
    void state5();
    void State2();
    void begin_turn();
    void update_state();
    void notice_player();

    void begin_walk();

    int update_fuse();
    void Throw();
    void pick_up(int);

    void update_shadow();
    int update_inert_variant();
    int update_eaten_by_yoshi();
    void explode_when_fallen_below_home();
    void check_interactions();
    void update_attached_pose();

    void begin_carried();
    void begin_thrown();
    void begin_respawn();
    void light_fuse(unsigned int);
    void explode();
    void chase_closest_player();
};

typedef char DaBmbCSizeMustBe0x400[sizeof(daBmb_c) == 0x400 ? 1 : -1];

#endif
