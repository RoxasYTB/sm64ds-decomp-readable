#ifndef DAIWANTE_C_H
#define DAIWANTE_C_H
#include "base_types.h"
#include "engine/model/model_simple.h"
#include "engine/collision/terrain_mesh_moving.h"
#include "game/actor/terrain_actor.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/model/model_blended.h"
#include "engine/model/model_shadow.h"
#include "engine/model/model_texture_pattern.h"

struct EyerokState;

struct daIwante_c : dBgActor_c {
    dCcAcPos_c md_cc_ac_pos_c;
    dExtBlendAnmModel_c m_blend_anm_model;
    dExtSimpleModel_c m_model2;
    dExtShadowModel_c m_shadow_model;
    dExtAnmTexPat_c m_texture_sequence;
    Matrix4x3 m_shadow_mtx;

    EyerokState *m_state;

    daPly_c *m_talk_player;

    s32 m_state_work0;
    s32 m_state_work1;
    s32 m_part_idx;
    s32 m_sub_state;

    Vector3 m_rest_pos;
    Vector3 m_spawn_pos;

    Vector3 m_target_pos;

    s32 m_horz_accel_step;
    u8  pad_4cc[0x4];

    u16 m_timer1;
    u16 m_timer2;

    u16 m_dust_counter;
    u8  pad_4d6[0x2];

    s8  m_hit_points;

    u8  m_pick_count;
    u8  pad_4da[0x2];

    Vector3 m_dust_pos[0x14];

    u32 m_dust_particle1[0x14];
    u32 m_dust_particle2[0x14];

    u16 m_tex_timer;
    u8  m_tex_phase;
    u8  pad_66f[0x3];
    u8  mStarId;
    s8  m_star_tracked;
    dBgW_KcMbg m_mesh_collider2;

    Matrix4x3 m_clsn_mat2;
    s32 m_hand_unique_id1;
    s32 m_hand_unique_id2;

    virtual ~daIwante_c();

    int Behavior();
    int cleanup_resources();
    int init_resources();
    void on_pending_destroy();
    int Render();

    int on_aimed_at_with_egg();

    int check_attacked();
    void set_rest_hit_volume();
    void set_pound_hit_volume();
    void update_texture_pattern();
    void begin_vulnerable();
    void end_vulnerable();
    void set_lowered_pose();
    int wait_for_hands_ready();
    int follow_phase();
    int get_player_depth_band();
    void pound_ground(int strength);
    int clamp_to_arena();
    int hand_defeat_execute();
    int hand_defeat_enter();
    int hand_pattern9_execute();
    int hand_pattern9_enter();
    int hand_pattern8_execute();
    int hand_pattern8_enter();
    int hand_pattern7_execute();
    int hand_pattern7_enter();
    int hand_pattern6_execute();
    int hand_pattern6_enter();
    int hand_pattern5_execute();
    int hand_pattern5_enter();
    int hand_pattern4_execute();
    int hand_pattern4_enter();
    int hand_waiting_execute();
    int hand_waiting_enter();
    int hand_rise_execute();
    int hand_rise_enter();
    int body_pattern_running_execute();
    int body_pattern_running_enter();
    s32 body_pattern9_execute();
    int body_pattern9_enter();
    int body_pattern8_execute();
    int body_pattern8_enter();
    s32 body_pattern7_execute();
    int body_pattern7_enter();
    s32 body_pattern6_execute();
    int body_pattern6_enter();
    s32 body_pattern5_execute();
    int body_pattern5_enter();
    int body_pattern4_execute();
    int body_pattern4_enter();
    int body_decision_execute();
    int body_decision_enter();
    int body_talk_execute();
    int body_talk_enter();
    int body_dormant_execute();
    int body_dormant_enter();
    int set_state(void *pv);
    void update_collision_matrix();
    void update_model_matrices();

    void on_stood_on(dActor_c *other);
    static void StoodOnCallback(dBgW *collider, dActor_c *owner, dActor_c *other);
};

typedef char EyerokSizeMustBe0x874[sizeof(daIwante_c) == 0x874 ? 1 : -1];

#endif
