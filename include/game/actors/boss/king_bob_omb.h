#ifndef DABOMBKING_C_H
#define DABOMBKING_C_H

#include "base_types.h"

#ifdef __cplusplus

#include "game/actor/enemy.h"
#include "engine/model/model_blended.h"
#include "engine/model/model_common.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"

struct daPly_c;

struct daBombking_c : dEnemyBase_c {
    virtual ~daBombking_c();

    dBgCh_Actr m_with_mesh_clsn;
    dExtBlendAnmModel_c m_blend_anm_model;
    dCcAcPos_c md_cc_ac_pos_c;
    dCcAcPos_c md_cc_ac_pos_c2;
    dExtCommonModel_c m_common_model;
    dExtShadowModel_c m_shadow_model;

    typedef int (daBombking_c::*state_function)();
    state_function *m_state;

    s32 m_spawned_id[2];
    u8  m_spawned_thrown[2];
    u8  pad_42e[0x2];
    daPly_c *m_talking_player;
    Matrix4x3 m_shadow_mtx;
    u8  pad_464[0x30];
    daPly_c *m_held_actor;
    u8  m_unused_alpha;
    u8  m_action_step;
    u8  pad_49a[0x2];
    s32 m_spawn_slot;
    s32 m_phase;
    Matrix4x3 m_hold_mtx;
    Vector3 m_arena_pos;
    Vector3 m_home_pos;

    Vector3 m_throw_pos;
    s16 m_init_angle_y;
    s16 m_target_ang_y;
    s32 m_anim_speed;
    s32 m_health;

    u8 m_throw_cooldown;

    u8 m_sound_cooldown;
    u8  m_music_layer3;
    s8 m_star_tracked;
    u8  m_intro_talked;
    u8  mStarID;
    u8 m_music_layer3_timer;
    u8  pad_50b[0x1];

    virtual s32   on_aimed_at_with_egg();

    int Behavior();
    int cleanup_resources();
    int init_resources();
    void on_pending_destroy();
    int Render();

    int check_knockback_hit();
    void detonate_spawned_bombs();
    int tick_defeated();
    int enter_defeated();
    int tick_walk_home();
    int enter_walk_home();
    int tick_throw_player();
    int enter_throw_player();
    int tick_carry_player();
    int enter_carry_player();
    int tick_grab_player();
    int enter_grab_player();
    int tick_get_up();
    int enter_get_up();
    int tick_knockback();
    int enter_knockback();
    int tick_damaged();
    int enter_damaged();
    int tick_home_talk();
    int enter_home_talk();
    int tick_return_home();
    int enter_return_home();
    int tick_bounce_off_hill();
    int enter_bounce_off_hill();
    int tick_thrown();
    int enter_thrown();
    int tick_held_by_player();
    int enter_held_by_player();
    int tick_throw_bomb();
    int enter_throw_bomb();
    int tick_chase();
    int enter_chase();
    int tick_activate();
    int enter_activate();
    int tick_intro_talk();
    int enter_intro_talk();
    int tick_inactive();
    int enter_inactive();
    void update_shadow();
    void shake_screen(int strength);
    int king_bob_omb_set_state(void *rec);
    void update_hand_matrix();
    void attach_held_player();
};

typedef char DaBombkingCSizeMustBe0x50c[sizeof(daBombking_c) == 0x50c ? 1 : -1];

#endif

#endif
