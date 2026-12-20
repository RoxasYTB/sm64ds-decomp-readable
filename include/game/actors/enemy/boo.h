#ifndef DATRS_C_H
#define DATRS_C_H
#include "base_types.h"

#include "game/actor/capturable_enemy.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"

struct BooFlagWord {
    u16 limit_z : 1, carrying : 1, follow_heading : 1, visible : 1, can_appear : 1, ground_seen : 1,
            hit_by_param3_player : 1, defeated : 1, mirrored : 1, sound_started : 1, cam_held : 1;
};
typedef char BooFlags16SizeMustBe0x2[sizeof(BooFlagWord) == 0x2 ? 1 : -1];

struct daTrs_c : dCapEnemy_c {
    s32 m_boo_defeat_count;
    dCcAcPos_c md_cc_ac_pos_c;
    dBgCh_Actr m_with_mesh_clsn;
    dExtAnmModel_c m_anm_model;

    dExtSimpleModel_c m_carried_model;
    dExtShadowModel_c m_shadow_model1;
    dExtShadowModel_c m_shadow_model2;

    daPly_c* m_closest_player;
    daPly_c* m_talk_player;
    dActor_c* m_found_actor;

    u32 m_big_boo_id;

    u32 m_spawner_id;

    u32 m_cached_actor_id;

    u32 m_spawned_actor_id;

    u16 m_carried_id;
    u8 pad_4a2[0x2];

    Mat4x3 m_shadow_mtx;
    Mat4x3 m_shadow_mtx2;

    FxVec3 m_carried_pos;

    FxVec3 m_carried_scale;

    FxVec3 m_home_pos;

    FxVec3 m_last_ground_pos;

    FxVec3 m_clsn_off;

    FxVec3 m_clsn_base;

    FxVec3 m_talk_cam_pos;
    FxVec3 m_talk_cam_look;

    FxVec3 m_cap_pos;
    s16 m_home_angle_x;
    s16 m_home_angle_y;
    s16 m_home_angle_z;
    u8 pad_576[0x6];

    s32 m_saved_music_volume;
    s32 m_dist_to_player;

    s32 m_clsn_scale;

    s32 m_speed_jitter;
    s32 m_turn_jitter;
    s32 m_clsn_radius;
    s32 m_clsn_height;

    s32 m_clsn_z_bias;
    s32 m_leash_dist;

    s32 m_child_deaths;

    s32 m_death_mode;
    s32 m_unused_death_word;
    u32 m_hurt_damage;
    s16 m_angle_to_player;
    s16 m_yaw_snapshot;

    s16 m_pre_knockback_angle_y;
    s16 m_knockback_angle_y;

    u16 m_wobble_phase;

    s16 m_carried_angle_y;
    s16 m_target_angle_y;

    u16 m_attack_timer;

    u16 m_chase_delay;

    u16 m_relocate_timer;

    u16 m_next_relocate_timer;
    u16 m_sound_count;

    u8 m_opacity;
    u8 m_target_opacity;

    u8 m_hit_points;
    u8 m_spawn_count;
    u8 m_state;
    u8 m_prev_state;
    u8 m_sub_state;

    u8 m_variant;
    s8 m_area_idx;
    u8 m_talk_step;

    u8 m_attack_repeats;
    u8 m_unused_flag;

    union {
        BooFlagWord m_boo_flags;
        u16 m_trs_flags;
    };
    u8 pad_5d6[0x2];
    u32 m_particle0;
    u32 m_particle1;

    virtual ~daTrs_c();

    virtual int on_yoshi_try_eat();
    virtual int on_aimed_at_with_egg();

    u32 get_param1() const;

    int behavior();
    int cleanup_resources();
    int init_resources();
    void on_pending_destroy();
    int render();

    void update_clsn_offset();
    int is_player_beyond_limit();
    void spawn_star_marker();
    void begin_defeat();
    unsigned char is_trap_occupied();
    void update_pose();
    void update_model_and_shadow();
    void update_star_gated_path_boo();
    void set_secondary_camera_focus();
    void update_child_spawner();
    void update_cage_boo();
    void update_cage_nonlethal_hit();
    void update_cage_dying();
    void update_cage_bounced_on();
    void update_cage_chase();
    int update_cage_inactive();
    void update_scripted_path_boo();
    void update_key_big_boo();
    void update_key_boo_relocate();
    void relocate_away_from_player();
    void update_key_boo_defeated();
    void update_key_boo_hit();
    void update_key_boo_talk();
    void update_key_boo_intro();
    void update_key_boo_attack();
    void update_key_boo_chase();
    void update_key_boo_init();
    void update_big_boo();
    void update_big_boo_approach();
    void update_big_boo_defeated();
    void update_big_boo_hit();
    void spawn_key();
    void award_star_and_arm_trap();
    void award_star_veneer();
    void award_star();
    void update_big_boo_bounced_on();
    void update_big_boo_chase();
    void update_big_boo_inactive();
    void update_leashed_boo();
    void update_boo();
    void update_defeated();
    void update_dying();
    void update_bounced_on();
    void update_leashed_chase();
    void update_chase();
    void update_nonlethal_hit();
    void update_emerge();
    void update_carried_item_pos();
    void handle_attack_status();
    void update_leashed_inactive();
    void update_inactive();
    void find_trap(unsigned int id);
    void find_parent_big_boo();
    void chase_mario_on_leash(int unused, s16 a2, int a3);
    void chase_mario(int min_dy_units, short turn_rate, int speed_factor);
    void set_vel_from_player_vel(int min_speed, int speed_factor);
    int deadband_step(int min_dy_units, int turn_rate, int speed_factor, int step);
    int get_attack_status();
    int update_during_death();
    int update_during_nonlethal_hit(int speed);
    int update_after_bounced_on(int arg);
    void reset_after_hit();
    void shake_after_hit();
    void move_during_hit(int cond, int val);
    void set_move_yaw_for_during_hit(int cond);
    int vanish_or_appear();
    void empty_oscillate_step();
    void oscillate(int force);
    void approach_target_opacity_and_update_scale();
    void spawn_courtyard_boo_triplet();
    int should_be_active();
    int should_be_stopped();
    void stop();
};

typedef char DaTrsCSizeMustBe0x5e0[sizeof(daTrs_c) == 0x5e0 ? 1 : -1];

#endif
