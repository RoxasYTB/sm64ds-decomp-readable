#ifndef DASTAR_C_H
#define DASTAR_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"

struct daPly_c;
struct dCamera_c;

struct daStar_c : dEnemyBase_c {
    enum MachineState {
        STATE_LAUNCH = 0,
        STATE_RISE = 1,
        STATE_FLY_TO_MARKER = 2,
        STATE_LAND = 3,
        STATE_IDLE = 4,
        STATE_COLLECT_BEGIN = 5,
        STATE_COLLECT_HOLD = 6,
        STATE_COLLECT_TALK = 7,
        STATE_BOUNCE = 8,
        STATE_WAIT_MARKER = 9,
        STATE_TOUCHED = 10,
        STATE_SAVE_MESSAGE = 11,
        STATE_PLAY_AND_END = 12,
        STATE_SPIN_AND_END = 13
    };

    enum Variety {
        KIND_PLACED = 0,
        KIND_BOUNCE = 1,
        KIND_LAUNCH = 2,
        KIND_WAIT_MARKER = 3,
        KIND_LAUNCH_TO_MARKER = 4,
        KIND_HELD = 5,
        KIND_SILVER_STARS = 6,
        KIND_HIDDEN = 7,
        KIND_OPEN_ANIM = 8,
        KIND_GET_ANIM = 9
    };

    enum PowerStarFlag {
        FLAG_NO_SPIN = 0x0001,
        FLAG_VISIBLE = 0x0002,

        FLAG_COLLECTED_MODEL = 0x0004,
        FLAG_NO_PICKUP = 0x0008,
        FLAG_WATER_MASK = 0x0030,
        FLAG_RELINK_MARKER = 0x0040,
        FLAG_SWITCH_STAR = 0x0080,
        FLAG_SWITCH_ON = 0x0100,
        FLAG_APPEARED = 0x0200,
        FLAG_ANSWER_MASK = 0x0c00,
        FLAG_COIN_REWARD = 0x1000
    };

    struct PowerStarFlagBits {
        u16 no_spin : 1;
        u16 visible : 1;
        u16 collected_model : 1;
        u16 no_pickup : 1;
        u16 water : 2;
        u16 relink : 1;
        u16 switch_star : 1;
        u16 switch_on : 1;
        u16 appeared : 1;
        u16 answer : 2;
        u16 coin_reward : 1;
        u16 pad_13 : 3;
    };

    enum StarWaterState {
        WATER_NONE = 0,
        WATER_TOUCH = 1,
        WATER_IN = 2
    };

    dCcAcPos_c md_cc_c;
    dBgCh_Actr m_with_mesh_clsn;
    dExtAnmModel_c m_anm_model1;
    dExtAnmModel_c m_anm_model2;
    dExtShadowModel_c m_shadow_model;

    Mat4x3 m_shadow_mtx;

    s32 m_ground_y;
    u32 m_sound_obj_id;
    u32 m_marker_id;
    daPly_c* m_player;
    s32 m_kind;

    union {
        s32 m_state;
        s32 m_state_alias;
    };
    s32 m_home_state;
    FxVec3 m_safe_pos;

    FxVec3 m_home_pos;
    FxVec3 m_cam_look_at;
    FxVec3 m_cam_pos;
    FxVec3 m_init_pos;
    s32 m_min_pos_y;
    s32 m_water_height;
    s32 m_sound_obj_sound_id;
    u16 m_seq_timer;
    u16 m_appear_timer;
    u16 m_sparkle_timer;
    u16 m_cam_seq;
    s8 m_marker_slot;
    s8 m_saved_area_id;
    u8 m_marker_type;
    u8 m_talk_step;
    u8 m_sound_obj_mode;
    union {
        u8 mStarID;
        u8 m_star_id_alias;
    };
    u8 m_sound_obj6_state;
    union {
        u8 m_in_ice_block;
        u8 m_in_ice_block_alias;
    };
    u8 m_ice_checked;
    u8 m_music_timer;
    union {
        u16 m_star_flags;
        u16 m_star_flags_alias;
        PowerStarFlagBits m_bits;
    };
    u8 pad_4a4[0x4];
    FxVec3 m_center;
    u32 m_particle[4];

    virtual ~daStar_c();

    virtual s32 on_yoshi_try_eat();
    virtual void on_turn_into_egg(daPly_c& player);

    void add_star_marker();
    void set_switch_state(int r1);
    int behavior();
    int cleanup_resources();
    s32 init_resources();
    int render();

    void reset_appearance();
    void init_get_anim();
    void init_open_anim();
    void spawn_collect_sound_obj(int arg);
    void check_ice_block();
    void collect_no_pose(daPly_c* arg);
    void seek_new_marker(daPly_c* player, int gate);
    u8 pick_talk_state();
    void relink_marker();
    void link_random_free_marker();
    void step_camera_cutscene();
    void place_camera_on_ring(dCamera_c* cam);
    int place_camera_at_star_camera(dCamera_c* cam);
    void probe_ground();
    int rearm_sound_obj6();
    void spawn_sound_obj6();
    void stop_collect_sound_obj();
    void empty_collect_talk_step();
    FxVec3 compute_star_center();
    void update_silver_trail_effect();
    void update_sparkle_effect();
    void spawn_pose_effects();
    void spawn_collect_effects();
    void update_trail_effect();
    void draw_shadow();
    void update_model_matrix();
    void finish_collection();
    void update_water();
    void on_bounce_land();
    void return_to_home();
    void check_bounds();
    void maybe_add_star_marker();
    void collect_by_egg(daPly_c* player);
    int collect(daPly_c* player);
    void check_pickup();
    void set_default_gravity();
    void stop_motion();
    void aim_arc_to(FxVec3* target, int height);
    void find_marker();
    int is_collect_talk_level();
    void state_spin_and_end();
    void state_play_and_end();
    void state_wait_marker();
    void state_bounce();
    void state_save_message();
    void state_collect_talk();
    void state_collect_hold();
    void state_collect_begin();
    int pick_collect_sound_id();
    void state_touched();
    void run_idle();
    void state_land();
    void state_fly_to_marker();
    void state_rise();
    void state_launch();
};

typedef char PowerStarSizeMustBe0x4c4[sizeof(daStar_c) == 0x4c4 ? 1 : -1];

#endif
