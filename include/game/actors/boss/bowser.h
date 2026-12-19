#ifndef DAKPA_C_H
#define DAKPA_C_H
#include "base_types.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_texture_pattern.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/hitbox_actor_position.h"

#include "game/actor/game_actor.h"

struct daKpa_c : dActor_c {
    dExtAnmModel_c m_anm_model;
    dExtAnmTexPat_c m_texture_sequence;
    dBgCh_Actr m_with_mesh_clsn;
    dExtShadowModel_c m_shadow_model;

    Matrix4x3 m_shadow_mtx;

    dCcAcPos_c md_cc_ac_pos_c;

    daPly_c *m_target_player;
    daPly_c *m_grabbed_player;
    s32 m_tail_unique_id;

    u32 m_arena_bg_unique_id;

    Vector3 m_home_pos;

    Vector3 m_ground_normal;

    Vector3 m_last_ground_pos;

    Vector3 m_foot_pos_a;
    Vector3 m_foot_pos_b;
    s32 m_dist_to_target;

    s32 m_swing_speed;
    s32 m_dist_to_center;
    s32 m_anim_speed;
    u16 m_timer;
    u16 m_step_counter;
    u16 m_fire_timer;
    s16 m_spin_speed;
    u8  pad_404[0x2];
    s16 m_angle_to_target;
    s16 m_angle_to_center;
    u8  pad_40a[0x2];
    s32 m_state;
    s32 m_hold_state;
    u8  m_variant_id;
    u8  m_pick_toggle;
    u8 m_choose_jump_only;
    u8  pad_417[0x1];
    u32 m_cond_flags;
    u8  m_opacity;
    u8  m_target_opacity;
    s8  m_health;
    u8  pad_41f[0x1];
    u16 m_unused_word;
    u8  m_airborne;
    u8  m_step;
    u8 m_talk_step;
    u8  m_hold_step;
    u8  m_drops_shadow;
    u8  m_bounce_on_land;
    u8  m_fireball_shots;
    u8  m_skip_idle_roll;
    u8  m_vanish_chance;
    u8  m_cap_actor_alive;

    Vector3 m_cam_look_at;
    Vector3 m_cam_pos;
    u8  m_cutscene_step;
    u8  m_cutscene_timer;
    u8  m_footfall_latch;
    u8  pad_447[0x1];
    s32 m_particle_handle;
    s32 m_sound_handle;
    s32 m_sound_id;
    virtual ~daKpa_c();

    int init_resources();
    int cleanup_resources();
    void on_pending_destroy();
    int Behavior();
    int Render();

    void update_footfalls();
    int get_mouth_fire_row();
    void init_animation(int idx, int anim_flags);
    int update_intro_camera();
    void loop_lay_down_animation();
    void set_tangible(int enable);
    void on_tail_released();
    void init_fight_state();
    void bowser_loop();
    void thrown_dropped_update();
    void held_update();
    void free_update();
    int check_fallen_off_stage();
    void act_tilt_lava_platform();
    void tilt_platform(int tilt_speed);
    void act_dead();
    int dead_final_stage_ending();
    int dead_default_stage_ending();
    void dead_hide();
    int dead_twirl_up();
    int dead_wait_for_mario();
    void dead_bounce();
    void fly_back_dead();
    void spawn_collectable();
    void act_dance();
    void act_jump_onto_stage();
    void set_goal_invisible();
    void act_thrown();
    int check_hit_mine();
    void act_charge_mario();
    void act_turn_from_edge();
    int turn_on_timer(unsigned short min_frames, int turn_step);
    void act_spit_fire_onto_floor();
    void act_hit_edge();
    void act_quick_jump();
    void act_big_jump();
    void short_second_hop();
    int bowser_land();
    int set_anim_jump();
    void act_hit_mine();
    void act_spit_fire_into_sky();
    void act_teleport();
    void act_walk_to_mario();
    void act_breath_fire();
    void act_default();
    void act_idle();
    void reset_fallen_off_stage();
    void bits_actions();
    void set_act_big_jump();
    void bits_action_list();
    void bitfs_actions();
    void bitdw_actions();
    void act_intro_walk();
    void act_wait();
    void run_intro_talk();
    int set_anim_look_down_stop_walk();
    int set_anim_slow_gait();
    int set_anim_look_up_and_walk();
    void update_model_matrix();
    bool bowser_is_anim_at_last_frame();
    void bounce_effects(u16 *counter);
    void spawn_shockwave();
};

typedef char BowserSizeMustBe0x454[sizeof(daKpa_c) == 0x454 ? 1 : -1];

#endif
