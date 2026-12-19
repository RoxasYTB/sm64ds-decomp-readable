#ifndef DAKING_DONKETU_C_H
#define DAKING_DONKETU_C_H

#include "base_types.h"

#ifdef __cplusplus

#include "game/actor/enemy.h"
#include "engine/model/model_shadow.h"
#include "engine/model/model_blended.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/collision/hitbox_actor_position.h"

struct daKing_Donketu_c : dEnemyBase_c {
    dCcAcPos_c md_cc_ac_pos_c;
    dBgCh_Actr m_with_mesh_clsn;

    dExtBlendAnmModel_c m_blend_anm_model;

    struct State {
        int (daKing_Donketu_c::*enter)();
        int (daKing_Donketu_c::*update)();
    };

    void *m_state;
    dExtShadowModel_c m_shadow_model;

    Matrix4x3 m_shadow_mtx;

    Vector3 m_spawn_pos;

    daPly_c *m_talk_player;

    Vector3 m_waypoints_a[8];
    Vector3 m_waypoints_b[8];

    Vector3 m_edge_pos;

    s32 m_state_scratch;

    s32 m_jump_count;

    s32 m_step_bone_idx;

    s32 m_coins_spawned;

    u8  m_waypoint_cursor;

    u8 m_landed_waypoint;

    s16 m_target_angle;

    u8  m_phase;

    u8  m_no_ground_ahead;

    u8 m_edge_recovered;

    u8  m_hits_remaining;

    u16 m_hit_cooldown;
    u8  pad_4ce[0x2];

    s32 m_state_param;

    Vector3 m_foot_pos[2];

    Vector3 m_ground_miss_pos;

    u32 mParticleId0;
    u32 mParticleId1;

    u32 m_sound_handle;

    virtual ~daKing_Donketu_c();

    virtual s32   on_aimed_at_with_egg();

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void on_pending_destroy();

    void renew_looped_particles();
    int enter_first_waypoint_hop();
    void spawn_landing_effects(int strength);
    void spawn_hit_particles(dActor_c *b);
    s32 handle_hit();
    int update_defeat();
    int enter_defeat();
    int update_defeat_cutscene3();
    int enter_defeat_cutscene3();
    int update_defeat_cutscene2();
    int enter_defeat_cutscene2();
    int update_defeat_cutscene1();
    short enter_defeat_cutscene1();
    int update_jump_end();
    int enter_jump_end();
    int update_leap_to_spawn();
    int enter_leap_to_spawn();
    int update_waypoint_hop();
    int enter_waypoint_hop();
    int update_first_waypoint_hop();
    int update_defeat_fall();
    int enter_defeat_fall();
    int update_edge_wobble();
    int enter_edge_wobble();
    int update_knocked_off_edge();
    int enter_knocked_off_edge();
    int update_hit_reaction();
    int enter_hit_reaction();
    int update_turn_to_spawn();
    int enter_turn_to_spawn();
    int update_chase();
    int enter_chase();
    int update_intro_talk_end();
    int enter_intro_talk_end();
    int update_intro_talk();
    int enter_intro_talk();
    void update_model_and_shadow();
};

typedef char DaKingDonketuCSizeMustBe0x504[
    sizeof(daKing_Donketu_c) == 0x504 ? 1 : -1];

#endif

#endif
