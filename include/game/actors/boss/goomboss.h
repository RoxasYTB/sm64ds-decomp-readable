#ifndef DAKURIKING_C_H
#define DAKURIKING_C_H

#include "base_types.h"
#include "engine/model/model_animated.h"
#include "engine/collision/terrain_query_actor.h"

#include "game/actor/enemy.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_shadow.h"
#include "engine/model/model_material_anim.h"
#include "engine/model/model_texture_pattern.h"
#include "engine/model/model_texture_srt.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/collision/hitbox_actor_position.h"

struct daKuriKing_c : dEnemyBase_c {
    dCcAcPos_c md_cc_cs[4];
    dExtAnmModel_c m_anm_model;
    dExtShadowModel_c m_shadow_models[3];

    Matrix4x3 m_shadow_matrices[3];

    Matrix4x3 m_body_matrix;
    Vector3 m_cyl_clsn_pos[3];
    dExtAnmMaterial_c m_material_changer;
    dExtAnmTexPat_c m_texture_sequence;
    dExtAnmTexSRT_c m_texture_transformer;
    dBgCh_Actr m_with_mesh_clsn;
    daPly_c *m_talk_player;
    s32 m_state;

    s32 m_spawn_pos_x;
    s32 m_spawn_pos_y;
    s32 m_spawn_pos_z;
    s32 m_mega_mushroom_id;
    u8  pad_5e0[0x4];
    s32 m_current_scale;
    s32 m_goomba_target_speed;
    s32 m_target_scale;
    s32 m_direction;
    s16 m_walk_angle;
    s16 m_walk_speed;
    s16 m_max_walk_speed;
    s16 m_scale_phase;
    u16 m_timer;
    u8  m_left_foot_stepped_on_ground;
    u8  m_right_foot_stepped_on_ground;

    u8  m_foot2_latch;
    u8  m_foot1_latch;
    u8  m_spawned_count;
    u8  m_sub_state;
    u8  m_size_index;
    u8  m_hurt_timer;
    u8  pad_606;
    u8  m_scale_steps;
    u8  m_no_shadow;
    u8  m_launched;
    u8  m_should_render;
    u8  m_wave_finished;
    u8  m_music_started;

    u8  pad_60d[0x3];

    virtual ~daKuriKing_c();

    virtual s32 Behavior();
    virtual s32 cleanup_resources();

    virtual s32 init_resources();
    virtual s32 Render();

    void set_defeat_talk_camera();
    void launch_vanish_copies();
    void set_other_copies_should_render(u8 value);
    int spawn_vanish_copy();
    void update_defeat();
    void enter_defeat();
    void update_scale_change();
    void enter_scale_change();
    void update_mega_knockback();
    void enter_mega_knockback();
    void update_knockback();
    void enter_knockback();
    void update_summon_goombas();
    void enter_summon_goombas();
    void update_player_behind();
    void update_walk();
    void enter_walk();
    void update_intro_talk_end();
    void update_intro_talk();
    void change_state(int i);
    void update_state();
    int advance_material_changer();
    int step_scale_transition();
    int stop_walking();
    int finish_turn_around();
    void turn_if_player_behind();
    int calc_walk_anim_speed();
    void update_max_walk_speed();
    void spawn_hit_particles(dActor_c *other, dCcAcPos_c *clsn, int mode);
    void handle_cylinder_hits();
    void update_body_matrix();
    void update_cylinders_and_footsteps();
    void walk_along_ring();
    void update_shadows();
    void update_model_matrix();
    void update_animation();
    int is_anim_playing(int idx);
    void play_anim(int);
    int cleanup_vanish_resources();
    int render_vanish();
    int behavior_vanish();
    int init_vanish_resources();
    Vector3 goomba_spawn_pos(int n_);
};

typedef char DaKuriKingCSizeMustBe0x610[sizeof(daKuriKing_c) == 0x610 ? 1 : -1];

#endif
