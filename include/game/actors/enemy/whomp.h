#ifndef DABTN_C_H
#define DABTN_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_animated.h"
#include "engine/collision/terrain_mesh_moving.h"
#include "engine/model/model_shadow.h"
#include "engine/model/model_texture_pattern.h"
#include "engine/collision/terrain_query_actor.h"

struct daBtn_c : dEnemyBase_c {
    dBgCh_Actr                 m_with_mesh_clsn;
    dExtAnmModel_c m_anm_model;
    dExtAnmTexPat_c m_texture_sequence;
    dExtShadowModel_c                  m_shadow_model;

    Matrix4x3 m_shadow_matrix;

    daPly_c *m_players[4];

    daPly_c *m_pounder;

    s32                          m_state;

    s32                          m_resume_state;
    s16                          m_target_angle;
    u8  pad_3ba[0x2];
    Vector3 m_spawn_pos;

    s32                          m_pitch_speed;
    s32                          m_unused_pitch_word_a;
    s32                          m_unused_pitch_word_b;

    Vector3 m_safe_pos;

    s16                          m_body_pitch;
    s16                          m_body_yaw;
    s16                          m_body_roll;
    s16                          m_spawn_angle_x;
    s16                          m_spawn_angle_y;
    s16                          m_spawn_angle_z;

    s32                          m_nearest_player;
    s32                          m_front_player;
    s32                          m_nearest_dist;
    s32                          m_front_dist;
    u16                          m_sub_timer;
    u16                          m_saved_state_timer;
    u8                           m_wobble_timer;
    u8                           m_hit_points;
    u8                           m_pounded;

    u8                           m_touched;
    u8                           m_should_render;

    u8                           m_coin_given;
    u8                           m_coins_left;
    u8 m_player_squashed;

    s8                           m_track_star_id;

    u8                           mStarID;
    u8                           m_step_played;
    u8                           m_resume_pending;
    u8                           m_sub_state;
    u8                           m_saved_sub_state;
    u8  pad_40e[0x2];

    s32                          m_tip_lift;
    u8                           m_is_king;
    u8  pad_415[0x3];
    dBgW_KcMbg           m_moving_mesh_collider;

    Matrix4x3 m_mesh_matrix;

    virtual ~daBtn_c() {}

    virtual s32   on_aimed_at_with_egg();
    virtual Vector3 on_aimed_at_with_egg_return_vec();

    virtual void on_hit_by_mega_char(daPly_c &player);

    s32 get_state() const;

    int Behavior();
    int cleanup_resources();
    int init_resources();
    int Render();

    typedef void (daBtn_c::*StateFunc)();

    void update_waiting();
    void update_walking();
    void update_king_walking();
    void update_leaning_in();
    void update_falling_on_face();
    void update_slamming_down();
    void update_getting_up();
    void update_turning_back();
    void update_defeated();
    void update_king_beaten();
    void update_wobbling();
    void update_knocked_over();

    int push_nearest_player();

    int enable_clsn_near_egg();

    void on_hit_by_egg(dActor_c *other);
    void track_nearest_players();
    void update_clsn_matrix();
    void update_model_and_shadow();

    int is_clsn_out_of_range(int range);

    void on_stood_on(dActor_c *other);
    static void StoodOnCallback(dBgW *collider, dActor_c *owner, dActor_c *other);
    void OnGround();
    void king_on_ground();
    void play_sfx_from_pound_animation();
};

typedef char DaBtnCSizeMustBe0x610[sizeof(daBtn_c) == 0x610 ? 1 : -1];

#endif
