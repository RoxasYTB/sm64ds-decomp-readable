#ifndef DAPLY_C_H
#define DAPLY_C_H
#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_texture_pattern.h"
#include "engine/model/model_material_anim.h"
#include "audio/sound_ids.h"

struct Vector316f;

struct dExtAnm2Model_c;
struct daShl_c;

enum PlayerCharacter {
    PLAYER_CHAR_MARIO = 0,
    PLAYER_CHAR_LUIGI = 1,
    PLAYER_CHAR_WARIO = 2,
    PLAYER_CHAR_YOSHI = 3
};

#define PLAYER_PARAM_CHAR_MASK 0xff

#define PLAYER_SF_ON_SLIPPERY_FLOOR  0x1
#define PLAYER_SF_MOUTHFUL           0x2
#define PLAYER_SF_CAMERA_ZOOM        0x4
#define PLAYER_SF_TELEPORT_REQUEST   0x8
#define PLAYER_SF_HIT_LEVEL_OBJECT   0x20
#define PLAYER_SF_TALK_PENDING       0x40
#define PLAYER_SF_ANIM_CHANGED       0x80
#define PLAYER_SF_JUMP_BUFFERED      0x100
#define PLAYER_SF_NO_WALL_SLIDE      0x200
#define PLAYER_SF_RELEASE_NO_CONTROL 0x400
#define PLAYER_SF_HELD_BY_MESSAGE    0x800
#define PLAYER_SF_FIRE_IN_MOUTH      0x1000

#define PLAYER_CLSN_GROUND    0x1
#define PLAYER_CLSN_WALL      0x2
#define PLAYER_CLSN_CEILING   0x4
#define PLAYER_CLSN_HEAD_BONK 0x8

#define HURT_KIND_MASK 7
#define HURT_KIND_SMALL 0
#define HURT_KIND_BIG 2
#define HURT_KIND_AIR 4
#define HURT_KIND_AIR_FROM_BEHIND 5
#define HURT_SOURCE_MASK 0xf0
#define HURT_SOURCE_EFFECT 0x10

#define SIGN_ANIM_WAIT        0
#define SIGN_ANIM_WALK        1
#define SIGN_ANIM_SQUAT_START 2
#define SIGN_ANIM_CRAWL_START 3

enum PlayerAnimFlags {
    PLAYER_ANIM_FLAG_LOOP = 0,
    PLAYER_ANIM_FLAG_ONCE = 0x40000000
};

enum PlayerAnimId {
    PLAYER_ANIM_ED_KISS_WAIT = 0x00,
    PLAYER_ANIM_ED_KISS_TO_POSE = 0x01,
    PLAYER_ANIM_E_DOWN = 0x02,
    PLAYER_ANIM_SHF_DIE = 0x03,
    PLAYER_ANIM_S_DIE = 0x04,
    PLAYER_ANIM_GAS_WAIT = 0x05,
    PLAYER_ANIM_GAS_DIE = 0x06,
    PLAYER_ANIM_FALL_DIE = 0x07,
    PLAYER_ANIM_LIE_END = 0x08,
    PLAYER_ANIM_LIE_WAIT = 0x09,
    PLAYER_ANIM_SLEEP_TO_LIE = 0x0a,
    PLAYER_ANIM_SLEEP_END = 0x0b,
    PLAYER_ANIM_SLEEP_WAIT = 0x0c,
    PLAYER_ANIM_SLEEP_START = 0x0d,
    PLAYER_ANIM_DAMAGE_START = 0x0e,
    PLAYER_ANIM_DAMAGE_WAIT = 0x0f,
    PLAYER_ANIM_RETURN_DOWN = 0x10,
    PLAYER_ANIM_E_SHOCK = 0x11,
    PLAYER_ANIM_SDOWN = 0x12,
    PLAYER_ANIM_BKDWN = 0x13,
    PLAYER_ANIM_SHFDN = 0x14,
    PLAYER_ANIM_JFDWN = 0x15,
    PLAYER_ANIM_FIREJMP = 0x16,
    PLAYER_ANIM_FJPEND = 0x17,
    PLAYER_ANIM_CARRY_LOST = 0x18,
    PLAYER_ANIM_STAR_GET = 0x19,
    PLAYER_ANIM_BROAD_JUMP = 0x1a,
    PLAYER_ANIM_BROAD_JUMP_END = 0x1b,
    PLAYER_ANIM_HANDSTAND_JUMP = 0x1c,
    PLAYER_ANIM_HANDSTAND_WAIT = 0x1d,
    PLAYER_ANIM_HANDSTAND_START = 0x1e,
    PLAYER_ANIM_HANDSTAND_END = 0x1f,
    PLAYER_ANIM_HANG_JUMP_UP = 0x20,
    PLAYER_ANIM_HANG_WAIT = 0x21,
    PLAYER_ANIM_HANG_START = 0x22,
    PLAYER_ANIM_HANG_UP = 0x23,
    PLAYER_ANIM_TREE_CLIMB = 0x24,
    PLAYER_ANIM_TREE_POSE = 0x25,
    PLAYER_ANIM_TREE_WAIT = 0x26,
    PLAYER_ANIM_TREE_START = 0x27,
    PLAYER_ANIM_WJMP = 0x28,
    PLAYER_ANIM_WSLD = 0x29,
    PLAYER_ANIM_BACK_JUMP = 0x2a,
    PLAYER_ANIM_BACK_JUMP_END = 0x2b,
    PLAYER_ANIM_SQUAT_WAIT = 0x2c,
    PLAYER_ANIM_SQUAT_START = 0x2d,
    PLAYER_ANIM_SQUAT_END = 0x2e,
    PLAYER_ANIM_CARRY_START = 0x2f,
    PLAYER_ANIM_CARRY_THROW = 0x30,
    PLAYER_ANIM_CARRY_POSE = 0x31,
    PLAYER_ANIM_CARRY_WALK = 0x32,
    PLAYER_ANIM_CARRY_WAIT = 0x33,
    PLAYER_ANIM_RIDE = 0x34,
    PLAYER_ANIM_RIDE_START = 0x35,
    PLAYER_ANIM_BRAKE = 0x36,
    PLAYER_ANIM_BREND = 0x37,
    PLAYER_ANIM_ATTACK1 = 0x38,
    PLAYER_ANIM_ATTACK2 = 0x39,
    PLAYER_ANIM_ATTACK3 = 0x3a,
    PLAYER_ANIM_HIPSR = 0x3b,
    PLAYER_ANIM_HIPAT = 0x3c,
    PLAYER_ANIM_HIPED = 0x3d,
    PLAYER_ANIM_LOST = 0x3e,
    PLAYER_ANIM_RUN = 0x3f,
    PLAYER_ANIM_SLDCT = 0x40,
    PLAYER_ANIM_SLIP = 0x41,
    PLAYER_ANIM_SLIPED = 0x42,
    PLAYER_ANIM_SLPBK = 0x43,
    PLAYER_ANIM_SLPLA = 0x44,
    PLAYER_ANIM_TRNED = 0x45,
    PLAYER_ANIM_TURN = 0x46,
    PLAYER_ANIM_WAIT = 0x47,
    PLAYER_ANIM_WALK = 0x48,
    PLAYER_ANIM_FLY_POSE = 0x49,
    PLAYER_ANIM_JUMP_TO_FLY = 0x4a,
    PLAYER_ANIM_ROLL_JUMP = 0x4b,
    PLAYER_ANIM_ROLL_JUMP_END = 0x4c,
    PLAYER_ANIM_TJMP1 = 0x4d,
    PLAYER_ANIM_TJMP2 = 0x4e,
    PLAYER_ANIM_2JMP1 = 0x4f,
    PLAYER_ANIM_2JMP2 = 0x50,
    PLAYER_ANIM_2JMPED = 0x51,
    PLAYER_ANIM_JMPED = 0x52,
    PLAYER_ANIM_JUMP = 0x53,
    PLAYER_ANIM_LAND = 0x54,
    PLAYER_ANIM_LAEND = 0x55,
    PLAYER_ANIM_ROLL = 0x56,
    PLAYER_ANIM_MONKEY_WAIT_L = 0x57,
    PLAYER_ANIM_MONKEY_WAIT_R = 0x58,
    PLAYER_ANIM_MONKEY_L_TO_R = 0x59,
    PLAYER_ANIM_MONKEY_R_TO_L = 0x5a,
    PLAYER_ANIM_MONKEY_START = 0x5b,
    PLAYER_ANIM_WALL_WALK_L = 0x5c,
    PLAYER_ANIM_WALL_WALK_R = 0x5d,
    PLAYER_ANIM_WALL_WAIT = 0x5e,
    PLAYER_ANIM_SPIN_JUMP = 0x5f,
    PLAYER_ANIM_SPIN_JUMP_END = 0x60,
    PLAYER_ANIM_SOFT_STEP = 0x61,
    PLAYER_ANIM_CRAWL_END = 0x62,
    PLAYER_ANIM_CRAWL = 0x63,
    PLAYER_ANIM_CRAWL_START = 0x64,
    PLAYER_ANIM_PUSH = 0x65,
    PLAYER_ANIM_SLIDING_KICK_END = 0x66,
    PLAYER_ANIM_SLIDING_KICK = 0x67,
    PLAYER_ANIM_ROLL_KICK = 0x68,
    PLAYER_ANIM_SFBDN = 0x69,
    PLAYER_ANIM_SFFDN = 0x6a,
    PLAYER_ANIM_PUTON_CAP = 0x6b,
    PLAYER_ANIM_Y_EAT = 0x6c,
    PLAYER_ANIM_Y_EAT_OUT = 0x6d,
    PLAYER_ANIM_Y_EAT_FAIL = 0x6e,
    PLAYER_ANIM_Y_EAT_SUCCESS = 0x6f,
    PLAYER_ANIM_Y_LAY_EGG = 0x70,
    PLAYER_ANIM_STRUGGLE = 0x71,
    PLAYER_ANIM_SHOOT_TO_FLY = 0x72,
    PLAYER_ANIM_SHOOT = 0x73,
    PLAYER_ANIM_SDROP_LEG = 0x74,
    PLAYER_ANIM_SDROP_LEG_WAIT = 0x75,
    PLAYER_ANIM_SDROP_LEG_END = 0x76,
    PLAYER_ANIM_SDROP_HIP_END = 0x77,
    PLAYER_ANIM_SDROP_HIP = 0x78,
    PLAYER_ANIM_SDROP_HIP_WAIT = 0x79,
    PLAYER_ANIM_SDROP_HEAD_END = 0x7a,
    PLAYER_ANIM_SDROP_HEAD_WAIT = 0x7b,
    PLAYER_ANIM_SDROP_HEAD = 0x7c,
    PLAYER_ANIM_SDROP_WAIT = 0x7d,
    PLAYER_ANIM_SDROP_WALK = 0x7e,
    PLAYER_ANIM_P_KOOPA_THROW = 0x7f,
    PLAYER_ANIM_P_KOOPA_H_WAIT = 0x80,
    PLAYER_ANIM_P_KOOPA_HOLD = 0x81,
    PLAYER_ANIM_FALL_SAND = 0x82,
    PLAYER_ANIM_SWIM_DIE = 0x83,
    PLAYER_ANIM_DROWN_DIE = 0x84,
    PLAYER_ANIM_RETURN_STAR = 0x85,
    PLAYER_ANIM_N_CARRY_START = 0x86,
    PLAYER_ANIM_N_CARRY_WAIT = 0x87,
    PLAYER_ANIM_N_CARRY_WALK = 0x88,
    PLAYER_ANIM_N_CARRY_POSE = 0x89,
    PLAYER_ANIM_N_CARRY_PUT = 0x8a,
    PLAYER_ANIM_N_CARRY_LOST = 0x8b,
    PLAYER_ANIM_DOOR_PUSH = 0x8c,
    PLAYER_ANIM_DOOR_PULL = 0x8d,
    PLAYER_ANIM_H_CARRY_START = 0x8e,
    PLAYER_ANIM_H_CARRY_WALK = 0x8f,
    PLAYER_ANIM_H_CARRY_WAIT = 0x90,
    PLAYER_ANIM_H_CARRY_THROW = 0x91,
    PLAYER_ANIM_STAR_OPEN = 0x92,
    PLAYER_ANIM_KEY_OPEN = 0x93,
    PLAYER_ANIM_KEY_GET = 0x94,
    PLAYER_ANIM_COLD_WAIT_START = 0x95,
    PLAYER_ANIM_COLD_WAIT = 0x96,
    PLAYER_ANIM_COLD_WAIT_END = 0x97,
    PLAYER_ANIM_PUTON_T_CAP = 0x98,
    PLAYER_ANIM_FIRST_CHANGE = 0x99,
    PLAYER_ANIM_SCALE_UP = 0x9a,
    PLAYER_ANIM_SU_JUMP_END = 0x9b,
    PLAYER_ANIM_SU_JUMP = 0x9c,
    PLAYER_ANIM_SU_WALK_END = 0x9d,
    PLAYER_ANIM_SU_WALK = 0x9e,
    PLAYER_ANIM_SU_WALK_START = 0x9f,
    PLAYER_ANIM_SU_WAIT = 0xa0,
    PLAYER_ANIM_SU_HIPED = 0xa1,
    PLAYER_ANIM_SU_HIPAT = 0xa2,
    PLAYER_ANIM_SU_HIPSR = 0xa3,
    PLAYER_ANIM_SU_RUN = 0xa4,
    PLAYER_ANIM_RETURN_NOCAP = 0xa5,
    PLAYER_ANIM_SWIM = 0xa6,
    PLAYER_ANIM_SWIM_IN = 0xa7,
    PLAYER_ANIM_SWIM_WAIT = 0xa8,
    PLAYER_ANIM_PADDLE1 = 0xa9,
    PLAYER_ANIM_PADDLE2 = 0xaa,
    PLAYER_ANIM_PADDLE_END = 0xab,
    PLAYER_ANIM_SWIM_STAR_GET = 0xac,
    PLAYER_ANIM_SWIM_DAMAGE = 0xad,
    PLAYER_ANIM_SWIM_ATTACK = 0xae,
    PLAYER_ANIM_SWIM_CARRY = 0xaf,
    PLAYER_ANIM_PADDLE_CARRY = 0xb0,
    PLAYER_ANIM_SWIM_THROW = 0xb1,
    PLAYER_ANIM_OP_GO = 0xb2,
    PLAYER_ANIM_OP_WAIT = 0xb3,
    PLAYER_ANIM_Y_OP_SIT_WAIT = 0xb4,
    PLAYER_ANIM_Y_OP_STAND_WAIT = 0xb5,
    PLAYER_ANIM_W_OP_POINT = 0xb6,
    PLAYER_ANIM_ED_WAIT = 0xb7,
    PLAYER_ANIM_ED_LOOK_LEFT = 0xb8,
    PLAYER_ANIM_ED_LOOK_LEFT_WAIT = 0xb9,
    PLAYER_ANIM_ED_LOOK_LEFT_END = 0xba,
    PLAYER_ANIM_ED_NOD = 0xbb,
    PLAYER_ANIM_ED_PUTUP_WAIT = 0xbc,
    PLAYER_ANIM_ED_CAP_OFF = 0xbd,
    PLAYER_ANIM_ED_CAP_OFF_WAIT = 0xbe,
    PLAYER_ANIM_ED_WAVE = 0xbf,
    PLAYER_ANIM_ED_FLY_START = 0xc0,
    PLAYER_ANIM_ED_FLY = 0xc1,
    PLAYER_ANIM_COUNT = 0xc2
};

enum PlayerNoControlKind {
    PLAYER_NOCTRL_STAR_EXIT = 0x00,
    PLAYER_NOCTRL_STAR_STAY = 0x01,
    PLAYER_NOCTRL_COLLECT = 0x02,
    PLAYER_NOCTRL_KEY_EXIT = 0x03,
    PLAYER_NOCTRL_FACE_CAMERA = 0x04,
    PLAYER_NOCTRL_WATCH_EVENT = 0x05,
    PLAYER_NOCTRL_WARP = 0x06,
    PLAYER_NOCTRL_ENTER_DOOR = 0x07,
    PLAYER_NOCTRL_CHANGE_CAP = 0x08,
    PLAYER_NOCTRL_BOO_CAGE = 0x09,
    PLAYER_NOCTRL_ENTER_STAR_DOOR = 0x0a,
    PLAYER_NOCTRL_UNLOCK_KEY_DOOR = 0x0b,
    PLAYER_NOCTRL_WAIT_BEFORE_WALK = 0x0c,
    PLAYER_NOCTRL_MEGA_GROW = 0x0d,
    PLAYER_NOCTRL_UNLOCK_STAR_DOOR = 0x0e,
    PLAYER_NOCTRL_PUT_CAP_BACK_ON = 0x0f,
    PLAYER_NOCTRL_CHARACTER_INTRO = 0x10,
    PLAYER_NOCTRL_WHITE_DOOR_STAR = 0x11,
    PLAYER_NOCTRL_HEAD_TRACK_TARGET = 0x12,
    PLAYER_NOCTRL_WAIT_FOR_BIG_DOOR = 0x13,
    PLAYER_NOCTRL_KIND_COUNT = 0x14
};

enum PlayerNoControlStep {
    PLAYER_NOCTRL_STEP_LAND = 0,
    PLAYER_NOCTRL_STEP_STAR_EXIT = 1,
    PLAYER_NOCTRL_STEP_COLLECT_END = 2,
    PLAYER_NOCTRL_STEP_STAND_AFTER_LANDING = 3,
    PLAYER_NOCTRL_STEP_HEAD_TURN = 4,
    PLAYER_NOCTRL_STEP_HEAD_TURN_END = 5,
    PLAYER_NOCTRL_STEP_STAND = 6,
    PLAYER_NOCTRL_STEP_ENTER_DOOR_PUSH = 7,
    PLAYER_NOCTRL_STEP_ENTER_DOOR_PULL = 8,
    PLAYER_NOCTRL_STEP_CHANGE_CAP = 9,
    PLAYER_NOCTRL_STEP_FIRST_CAP_EVENT = 10,
    PLAYER_NOCTRL_STEP_BOO_CAGE_RISE = 11,
    PLAYER_NOCTRL_STEP_BOO_CAGE_SHRINK = 12,
    PLAYER_NOCTRL_STEP_BOO_CAGE_FALL = 13,
    PLAYER_NOCTRL_STEP_WAIT_BEFORE_WALK = 14,
    PLAYER_NOCTRL_STEP_WALK_INTO_STAR_DOOR = 15,
    PLAYER_NOCTRL_STEP_UNLOCK_KEY_DOOR = 16,
    PLAYER_NOCTRL_STEP_MEGA_GROW = 17,
    PLAYER_NOCTRL_STEP_UNLOCK_STAR_DOOR = 18,
    PLAYER_NOCTRL_STEP_WAIT_FOR_BIG_DOOR = 19,
    PLAYER_NOCTRL_STEP_OPEN_MESSAGE = 20,
    PLAYER_NOCTRL_STEP_WAIT_MESSAGE = 21,
    PLAYER_NOCTRL_STEP_PUT_CAP_ON_LAND = 22,
    PLAYER_NOCTRL_STEP_PUT_CAP_ON = 23,
    PLAYER_NOCTRL_STEP_DOOR_REWARD = 24,
    PLAYER_NOCTRL_STEP_FIRST_CHANGE = 25,
    PLAYER_NOCTRL_STEP_HEAD_TRACK = 26
};

enum PlayerTalkStep {
    PLAYER_TALK_STEP_TURN = 0,
    PLAYER_TALK_STEP_OPEN_MESSAGE = 1,
    PLAYER_TALK_STEP_READ = 2,
    PLAYER_TALK_STEP_HELD_BY_ACTOR = 3,
    PLAYER_TALK_STEP_END = 4,
    PLAYER_TALK_STEP_END_DELAYED = 5,
    PLAYER_TALK_STEP_RELEASE = 6,
    PLAYER_TALK_STEP_RELEASE_DELAYED = 7,
    PLAYER_TALK_STEP_FADE_MUSIC = 8
};

enum PlayerWaitStep {
    PLAYER_WAIT_STEP_STAND = 0,
    PLAYER_WAIT_STEP_FALL_ASLEEP = 1,
    PLAYER_WAIT_STEP_ASLEEP = 2,
    PLAYER_WAIT_STEP_LIE_DOWN = 3,
    PLAYER_WAIT_STEP_LYING = 4,
    PLAYER_WAIT_STEP_SHIVER_START = 5,
    PLAYER_WAIT_STEP_SHIVER = 6,
    PLAYER_WAIT_STEP_TIRED_START = 7,
    PLAYER_WAIT_STEP_TIRED = 8,
    PLAYER_WAIT_STEP_END = 9,
    PLAYER_WAIT_STEP_IN_GAS = 10
};

enum PlayerSwimStep {
    PLAYER_SWIM_STEP_ENTER = 0,
    PLAYER_SWIM_STEP_IDLE = 1,
    PLAYER_SWIM_STEP_STROKE1 = 2,
    PLAYER_SWIM_STEP_KICK = 3,
    PLAYER_SWIM_STEP_STROKE2 = 4,
    PLAYER_SWIM_STEP_ATTACK_START = 5,
    PLAYER_SWIM_STEP_ATTACK = 6,
    PLAYER_SWIM_STEP_GRAB = 7,
    PLAYER_SWIM_STEP_CARRY = 8,
    PLAYER_SWIM_STEP_THROW = 9
};

enum PlayerYoshiPowerStep {
    PLAYER_YOSHI_STEP_TONGUE_OUT = 0,
    PLAYER_YOSHI_STEP_TONGUE_BACK = 1,
    PLAYER_YOSHI_STEP_TONGUE_REWIND = 2,
    PLAYER_YOSHI_STEP_SWALLOW = 3,
    PLAYER_YOSHI_STEP_SPIT = 4,
    PLAYER_YOSHI_STEP_BREATHE_FIRE = 5,
    PLAYER_YOSHI_STEP_THROW_EGG = 6
};

enum PlayerInYoshiMouthStep {
    PLAYER_MOUTH_STEP_EATEN = 0,
    PLAYER_MOUTH_STEP_HIDDEN = 1,
    PLAYER_MOUTH_STEP_SPAT_OUT = 2,
    PLAYER_MOUTH_STEP_IN_EGG = 3
};

enum PlayerBowserTailStep {
    PLAYER_KOOPA_STEP_GRAB = 0,
    PLAYER_KOOPA_STEP_SWING = 1,
    PLAYER_KOOPA_STEP_THROW = 2
};

enum PlayerClimbStep {
    PLAYER_CLIMB_STEP_GRAB = 0,
    PLAYER_CLIMB_STEP_HOLD = 1
};

struct daPly_c : dActor_c {
    struct State {
        int (daPly_c::*m_init)();
        int (daPly_c::*m_main)();
        int (daPly_c::*m_cleanup)();
    };

    u8  pad_0d4[0x8];

    struct Models {
        dExtAnm2Model_c *m_body_models[5];

        dExtAnmModel_c m_anm_model1;

        dExtSimpleModel_c *m_head_models[8];

        dExtAnmModel_c m_anm_model2;

        dExtSimpleModel_c *m_sleep_bubble_model;

        dExtAnmTexPat_c m_tex_seq_body[4];
        dExtAnmMaterial_c m_mat_changer[2];
        dExtAnmTexPat_c m_tex_seq_player[2];

        int *m_body_tex_params[4];
        int *m_head_tex_params[8];
    } m_models;

    dExtShadowModel_c m_shadow_model;

    dCcAcPos_c md_cc_ac_pos_c;

    dCcAcPos_c m_attack_clsn;
    daShl_c *m_riding_shell;
    dActor_c *m_held_obj;
    dActor_c *m_grabbed_by_actor;
    dActor_c *m_obj_in_mouth;
    dActor_c *m_attached_actor;

    fBase_c *m_talk_actor;

    dActor_c *m_line_clsn_actor;

    State *m_state;

    State *m_prev_state;

    State *m_requested_state;

    dCc_c *m_climb_clsn;

    dBgCh_Actr m_mesh_clsn;

    Vector3 m_spawn_pos;
    Vector3 m_pre_clsn_pos;

    Vector3 m_floor_normal;

    Vector3 m_wall_normal;

    Vector3 m_sleep_bubble_scale;

    Vector3 *m_trail_pos;
    u8 *m_trail_flags;

    u16 m_head_bone_rot[3];
    u8 pad_586[0x2];
    dActor_c **m_held_obj_queue;

    union Matrix4x3 m_held_obj_matrix;

    union Matrix4x3 m_shadow_matrix;

    union Matrix4x3 m_head_matrix;

    s32 m_vs_yoshi_material_param;
    s32 m_looping_sound_handle;
    s32 m_surface_sound_handle;
    s32 m_particle1;
    s32 m_particle2;
    s32 m_particle3;

    s32 m_water_move_particle;
    s32 m_water_still_particle;
    u32 m_char_file_base;
    s32 m_prev_vert_speed;
    s32 m_ground_y;

    s32 m_probed_ground_y;

    s32 m_water_surface_y;

    s32 m_toxic_surface_y;

    s32 m_tongue_hit_dist;

    s32 m_floor_class;
    s32 m_floor_camera_behavior;
    s32 m_floor_view_id;
    s32 m_surface_type;

    s32 m_probed_surface_type;

    s32 m_ground_sound_type;
    s32 m_floor_path_id;
    s32 m_hurt_damage;

    u32 m_powerup_music;
    u32 m_state_music;
    u32 m_playing_music;
    s32 m_peak_y;
    s32 m_attach_offset_y;
    s32 m_sink_depth;

    s32 m_model_offset_y;
    s32 m_model_offset_z;
    s16 m_spawn_angle_y;

    s16 m_floor_angle;
    s16 m_angle_y_speed;

    s16 m_angle_x_speed;
    u16 m_invincible_timer;
    u16 m_prev_area_id;
    u16 m_state_timer;
    u16 m_state_wait_timer;

    u16 m_jump_combo_timer;
    u16 m_punch_kick_cooldown;

    u16 m_stick_grace_timer;
    u16 m_powerup_timer;
    u16 m_crouch_timer;

    u16 m_scale_anim_timer;
    u16 m_hold_heavy_timer;

    u16 m_climb_cooldown;
    u16 m_walk_timer;

    u16 m_water_run_timer;
    u16 m_quicksand_run_timer;

    u16 m_fire_timer;

    u16 m_balloon_timer;

    u16 m_mega_timer;

    u16 m_quicksand_jump_timer;
    u16 m_mouth_hold_timer;
    u16 m_teleport_timer;

    u16 m_air_drain_counter;
    u16 m_unused_jump_word;
    u16 m_state_flags;
    u16 m_mega_kill_count;
    s16 m_desired_angle_y;
    s16 m_prev_desired_angle_y;
    s16 m_pre_clsn_angle_y;
    u8  m_player_no;
    u8  m_character;
    u8  pad_6da[0x1];
    u8  m_body_model_id;
    u8  m_prev_character;
    u8  m_hat_character;
    u8  m_is_airborne;
    u8  m_land_sound_played;

    u8 m_is_braking;
    u8  m_jump_combo_stage;
    u8  m_punch_kick_step;
    u8  m_state_step;
    u8  m_is_sliding_on_ground;
    u8  m_state_work;
    u8  m_state_phase;
    u8  m_slide_stopped_timer;
    u8  m_teleport_id;
    u8  m_clsn_flags;

    u8 m_water_run_latch;
    u8 m_quicksand_run_flags;

    u8 m_detect_water;

    u8 m_dash_boost_timer;

    u8  m_unused_yoshi_power_flag;
    u8 pad_6ef[0x1];

    u16 m_turn_ramp;

    u8 m_scale_anim_step;
    u8 m_scale_anim_kind;

    u8 m_fire_breaths;
    u8  m_opacity;
    u8  m_is_control_disabled;
    u8  m_swim_music_pushed;

    u8 m_is_fire;
    u8  m_is_metal;

    u8 m_drawn_is_metal;
    u8  m_is_vanish;
    u8  m_player_tex_frame;
    u8  m_is_balloon;
    u8 m_drawn_is_balloon;
    u8  m_has_wings;
    u8 m_drawn_has_wings;
    u8 m_drawn_has_no_cap;

    u8 m_powerup_blink_on;
    u8  m_is_mega;
    u8  m_egg_params;
    u8  pad_705[0x1];
    u8  m_is_underwater;
    u8  m_is_in_shallow_water;

    u8 m_is_taking_damage;
    u8  m_is_no_control;
    u8  m_no_ctrl_kind;
    u8  m_is_opening_big_door;
    u8  m_state_arg;
    u8  m_is_fall_screaming;
    u8  m_slide_type;

    u8 m_snap_to_floor;

    u8 m_is_walk_pace;

    u8 m_level_entry_done;
    u8  m_is_in_air_state;
    u8  m_is_body_clsn_enabled;
    u8  m_use_alt_body_model;
    u8  m_use_far_camera;

    u8 m_skip_ground_update;

    u8 m_hide_shadow;
    u8  m_loaded_resource_flags;
    s8  m_key_model_id;
    u8  m_has_no_cap;
    u8  m_jumped_from_quicksand;

    u8 m_ground_sub_sound_active;

    u8 m_damage_tick_timer;

    u8 mEventId;
    u8 m_event_step;
    u8 m_event_wait;
    u8  m_sleep_stage;

    u8 m_restore_music_volume;

    u8 m_mute_sleep_voice;

    u8 m_owl_far_camera;

    u8 m_play_music_after_talk;

    u8 m_attack_clashed;

    u8 m_anim_script_id;
    u8 m_anim_script_step;
    u8 pad_729[0x3];

    dActor_c *m_cap_actor;

    u8 m_spline_keyframe;
    u8 pad_731[0x3];
    s32 m_spline_keyframe_fraction;
    s32 m_spline_state;
    u16 m_cap_flags;

    u16 m_cap_timer;

    u16 m_cap_palette_blend;

    u8 m_head_rot_mode;

    u8 m_root_motion_mode;

    Vector3 m_state_target;

    Vector3 m_state_anchor;

    s16 m_spine_rot[3];

    s16 m_head_rot[3];

    static State ST_WAIT;
    static State ST_OWL;

    daPly_c();
    virtual ~daPly_c();
    virtual s32  init_resources();
    virtual s32  cleanup_resources();
    virtual s32  Behavior();
    virtual s32  Render();
    virtual void on_pending_destroy();
    virtual int  on_yoshi_try_eat();       

    int burn();
    int can_enter_door(const u8 door);
    int can_pause();
    int can_warp();
    int drop_actor();
    int finished_anim();
    int get_health();
    int get_hurt_state();
    int get_talk_state();
    int has_finished_talking();
    int has_no_cap();
    int heal(const int amt);
    int Hurt(const Vector3 &, const u32, const fx32, const u8, const u8, const u8);
    int is_anim(const u32 a);
    int is_being_shot_out_of_cannon();
    int is_collecting_cap();
    int is_diving();
    int is_entering_level();
    int is_front_sliding();
    int is_in_air();
    int is_inside_of_cannon();
    int is_on_shell();
    int is_opening_door_with_star();

    int change_state(State &state);
    bool is_state(State &state);
    int is_state_entering_level();
    int jump_into_boo_cage(Vector3 & v_);
    int lost_grabbed_object();
    int set_no_control_state(const u8 a_, const int b, const u8 c_);
    int shock(const u32 j);

    int show_message(fBase_c &a_, const u32 b, const Vector3 *v, const u8 d_, const u8 e_);
    int show_message2(fBase_c &actor_, const u32 msg, const Vector3 *pos, const u8 d_, const u8 e_);
    int st_back_flip_init();
    int st_balloon_cleanup();
    int st_balloon_init();
    s32 st_balloon_main();
    int st_bonk_init();
    int st_bonk_main();
    int st_bowser_earthquake_init();
    int st_bowser_earthquake_main();
    int st_burn_fire_init();
    int st_burn_fire_main();
    int st_burn_lava_init();
    int st_burn_lava_main();
    int st_butt_slide_init();
    int st_butt_slide_main();
    int st_camera_zoom_cleanup();
    int st_camera_zoom_init();
    int st_camera_zoom_main();
    int st_cannon_cleanup();
    int st_cannon_init();
    int st_cannon_main();
    int st_ceiling_grate_init();
    int st_ceiling_grate_main();

    int start_climb(dCc_c *);
    int st_climb_cleanup();
    int st_climb_init();
    int st_climb_main();
    int st_crawl_init();
    int st_crawl_main();
    int st_crazed_crate_cleanup();
    int st_crazed_crate_init();
    int st_crazed_crate_main();
    int st_crouch_init();
    int st_crouch_main();
    int st_dead_hit_init();
    int st_dead_hit_main();
    int st_dead_pit_init();
    int st_dead_pit_main();
    int st_debug_fly_init();
    int st_debug_fly_main();
    int st_dive_init();
    int st_dizzy_stars_cleanup();
    int st_dizzy_stars_init();
    int st_dizzy_stars_main();
    int st_electrocute_init();
    int st_electrocute_main();
    int st_ending_fly_init();
    int st_ending_fly_main();
    int st_fall_init();
    int st_fall_main();
    int st_fly_init();
    int st_fly_main();
    int st_grab_bowser_tail_cleanup();
    int st_grab_bowser_tail_init();
    int st_grab_bowser_tail_main();
    int st_grabbed_cleanup();
    int st_grabbed_init();
    int st_grabbed_main();
    int st_ground_pound_cleanup();
    int st_ground_pound_init();
    int st_ground_pound_main();
    int st_headstand_jump_init();
    int st_headstand_init();
    int st_headstand_main();
    int st_hold_heavy_init();
    int st_hold_heavy_main();
    int st_hold_light_cleanup();
    int st_hold_light_init();
    int st_hold_light_main();
    int st_hurt_water_init();
    int st_hurt_water_main();
    int st_hurt_cleanup();
    int st_hurt_init();
    int st_hurt_main();

    int st_in_yoshi_mouth_cleanup();
    int st_in_yoshi_mouth_init();
    int st_in_yoshi_mouth_main();
    int st_jump_quicksand_init();
    int st_jump_quicksand_main();
    int st_jump_init();
    int st_jump_main();
    int st_land_init();
    int st_land_main();
    s32 st_null_cleanup();
    int st_null_init();
    s32 st_null_main();
    int st_ledge_grab_init();
    int st_ledge_grab_main();
    int st_ledge_hang_cleanup();
    int st_ledge_hang_init();
    int st_ledge_hang_main();
    s32 st_level_enter_cleanup();
    int st_level_enter_init();
    int st_level_enter_main();
    int st_long_jump_init();
    int st_long_jump_main();
    int st_metal_water_ground_init();
    int st_metal_water_ground_main();
    int st_metal_water_water_init();
    int st_metal_water_water_main();
    int st_no_control_cleanup();
    int st_no_control_init();
    int st_no_control_main();
    int st_on_wall_init();
    int st_on_wall_main();
    int st_opening_wake_up_init();
    int st_opening_wake_up_main();
    int st_owl_cleanup();
    int st_owl_init();
    int st_owl_main();
    int st_punch_kick_init();
    int st_punch_kick_main();
    int st_respawn_init();
    int st_respawn_main();
    int st_shell_cleanup();
    int st_shell_init();
    int st_shell_main();
    int st_side_flip_init();
    int st_side_flip_main();
    int st_slide_kick_recover_init();
    int st_slide_kick_init();
    int st_slide_kick_main();
    int st_slope_jump_init();
    int st_slope_jump_main();
    int st_small_launch_up_init();
    int st_small_launch_up_main();
    int st_spin_cleanup();
    int st_spin_init();
    int st_spin_main();
    int st_squish_cleanup();
    int st_squish_init();
    int st_squish_main();
    int st_stomach_slide_init();
    int st_stomach_slide_main();
    int st_stuck_in_ground_init();
    int st_stuck_in_ground_main();
    int st_swallow_init();
    int st_swallow_main();
    int st_sweep_kick_init();
    int st_sweep_kick_main();
    int st_swim_cleanup();
    int st_swim_init();
    int st_swim_main();
    int st_swing_player_cleanup();
    int st_swing_player_init();
    int st_swing_player_main();
    int st_talk_cleanup();
    int st_talk_init();
    int st_talk_main();
    int st_teleport_init();
    int st_teleport_main();
    int st_throw_init();
    int st_throw_main();
    int st_thrown_cleanup();
    int st_thrown_init();
    int st_thrown_main();
    int st_tornado_spin_init();
    int st_tornado_spin_main();
    int st_turn_around_init();
    int st_turn_around_main();
    int st_wait_quicksand_init();
    int st_wait_quicksand_main();
    int st_wait_cleanup();
    int st_wait_init();
    int st_wait_main();
    int st_walk_init();
    int st_walk_main();
    int st_wall_jump_init();
    int st_wall_jump_main();
    int st_wall_slide_init();
    int st_wall_slide_main();
    int st_water_jump_init();
    int st_wind_carry_init();
    int st_wind_carry_main();
    int st_yoshi_power_cleanup();
    int st_yoshi_power_init();
    int st_yoshi_power_main();
    int start_talk(fBase_c &actor_, const bool b_);
    int try_enter_star_door(Vector3 &pos_, const s16 kind);
    int try_exit_white_door_with_star();
    int try_grab(dActor_c & actor_);
    int try_talk_to_door(const u8 a);
    int try_talk_to_key_door();
    int release_from_talk(const u16 x);
    int crush_from_above(const u32 arg_);
    int is_in_no_control_kind(const u8 h);
    int end_watch_event(const u8 a);
    int is_unlocking_key_door();
    int get_camera_zoom_state();
    u32 get_body_model_id(u32 a, bool b_) const;
    void blow_away(const s16 v);
    void Bounce(const fx32);
    void spin_bounce(const fx32);
    void enter_whirlpool();
    int enter_tornado(dActor_c *);
    int eaten_by_bubba(dActor_c *);
    int eaten_by_yoshi(daPly_c *);
    int is_ground_pounding();
    dExtAnm2Model_c *get_body_model();
    void inc_mega_kill_count();
    void init_balloon_mario();
    void init_fire_yoshi();
    void init_metal_wario();
    void init_vanish_luigi();
    void init_wing_feathers(const bool b_);
    void open_big_door();
    void play_mamma_mia_sound();
    void register_egg_coin_count(const u32 count, const bool b2, const bool b3);
    void set_anim(const u32, const int, const fx32, const u16);
    void set_new_hat_character(const u32 p1, const u32 p2, const bool p3);
    void set_real_character(const u32 chr_);
    void turn_off_toon_shading(const u32 j);

    int despawn(u8 *, const int, const int);
    int set_walk_speed(u8 *, const int, const int);
    int turn_to_angle(u8 *, const int, const int);
    void change_anim_script(const u32);
    int set_anim_script(u8 *, const int, const int);
    int knock_away(u8 *, const int, const int);
    int give_wings_command(u8 *, const int, const int);
    int press_buttons(u8 *, const int, const int);
    int play_bank3_sound(u8 *, const int, const int);
    int play_bank0_sound(u8 *, const int, const int);
    int play_voice(u8 *, const int, const int);
    int fall_asleep_command(u8 *, const int, const int);
    int set_actor_flags_command(u8 *, const int, const int);
    int walk_to_pos(u8 *, const int, const int);
    int set_pose_from_record(u8 *, const int, const int);
    int run_command(u8 *, const int, const int);

    void end_state_music(const u32);
    void start_state_music(const u32);
    void end_powerup_music(const u32);
    void start_powerup_music(const u32);

    void update_walk_anim();
    int hide_in_yoshi_mouth();
    int try_enter_burn_lava_state();
    int get_egg_wobble(u8 *, u8 *);
    int is_inside_egg();
    int check_tongue_hit();
    dActor_c *find_eat_target();
    void clear_mouth_object();
    void reset_yoshi_mouth_anim();
    int blow_off_cap();
    int drop_star();
    void update_dizzy_stars();
    int throw_held_obj();
    void set_tongue_attack_clsn();

    void spline_get_weights(fx32 *);
    void clear_climb_collider();
    void leave_shell_ride();
    void start_paddle_end();
    void start_swim_attack_anim();
    void start_paddle_stroke2();
    void start_paddle_stroke1();
    void play_landing_effects();
    int tongue_wall_probe();
    void start_hurt_fall_anim();
    int drop_held_obj();
    void UpdateScaleAnim();
    int try_enter_cannon_state();
    int try_enter_big_fall_landing();
    void play_character_sound();

    void end_all_powerups();
    void release_held_and_mouth_objs(const int);
    void clear_held_obj_queue();
    void end_mega();
    void end_metal();
    void end_vanish();
    void init_mega();
    void update_character_change();
    int is_changing_cap();
    void start_cap_change();
    int count_mash_inputs();
    int get_head_model_id(const int, const int);
    void update_yoshi_trail();
    void set_vert_speed_by_char_factor(const fx32);
    void update_pos_with_surface_forces(dCc_c *);
    int loop_endless_stairs();
    void spawn_mega_footstep();
    void spawn_ground_dust();
    void play_slide_sound_and_dust();
    void spawn_mega_landing_puff();
    int apply_current_flow();
    int update_quicksand();
    int apply_floor_path_push(const int);
    int get_floor_class();
    void begin_sliding(const u32);
    int should_begin_sliding();
    int is_facing_downhill();
    int apply_slope_accel();
    int snap_to_slide_ground();
    int update_sliding(const int);
    int floor_is_slippery();
    int check_water_entry(const int);
    int check_ground_events();

    void update_ground_sub_sound();
    void update_toxic_damage();
    void probe_surfaces();
    void set_floor_surface_info(const dBgPi &);
    int is_wall_ahead(const int, const int);
    int try_enter_on_wall(const int);
    int try_enter_wall_slide(const int);
    void start_wall_bonk(const int);
    int try_wall_bonk(const int);
    int check_wall_hit();
    int SnapToFloor();
    void update_mesh_collision(const int);
    void arm_quicksand_run_timer();
    void arm_water_run_timer();
    void update_ground_collision();
    void check_warp_request();
    void play_landing_sound_once();
    int anim_spline_poll(int *);
    void anim_spline_init();
    void spawn_jumbo_star_fly_particles(const Vector3 *);
    void jumbo_star_cutscene_flying();
    int jumbo_star_cutscene_taking_off();
    void jumbo_star_cutscene_falling();
    void advance_cutscene_step();
    int start_opening_wait();
    int update_event();
    void start_event(const u32);
    int try_start_level_entry_event();
    int turn_toward_state_target();
    void spawn_stuck_in_ground_particles();
    int check_death_barrier();
    void check_fell_out_of_world();
    int die(const int);
    int cast_vertical_line(const int, const int, int *);
    int try_enter_squish_state();
    int get_ceiling_height(const int);
    int try_snap_to_ground();
    int check_squish_ground();
    int try_enter_teleport_state();
    void update_level_enter_show_key();

    void launch_level_enter();
    void update_level_enter_fly_in();
    void finish_level_enter();
    void update_level_enter_landing();
    void update_level_enter_fall();
    int try_load_returned_key_model();
    void start_level_entry(const int);
    int try_no_control_splash();
    void start_no_control_camera();
    u8 update_head_track_target();
    int update_first_change();
    int update_door_reward();
    int update_unlock_key_door();
    int update_walk_into_star_door();
    int update_wait_before_walk();
    int update_unlock_star_door();
    int update_enter_door();
    int update_mega_grow();
    int update_boo_cage_fall();
    int update_boo_cage_shrink();
    int update_boo_cage_rise();
    int update_no_control_head_turn();
    int wait_no_control_message();

    int open_no_control_message();
    int update_first_cap_event();
    int update_collect_end();
    int update_star_exit();
    int wait_for_no_control_landing();
    void float_to_water_surface();
    void start_wait_for_big_door();
    void start_head_track_target();
    void start_white_door_reward();
    void start_character_intro();
    void start_put_on_cap();
    void start_unlock_star_door();
    void start_mega_grow();
    void start_unlock_key_door();
    void start_wait_before_walk();
    void start_enter_star_door();
    void start_boo_cage_jump();
    void start_change_cap();
    void start_enter_door();
    void start_warp();
    void start_watch_event();
    void start_no_control_facing_camera();
    void clear_no_control();
    void finish_door_sequence();
    int is_water_below_surface();
    void play_balloon_bounce_sound();
    int release_owl();
    int grab_owl(dActor_c *, Vector3 *);

    int has_control();
    void apply_pending_hat_character();
    void release_vs_anim_files();
    void load_vs_anim_files();
    void set_sign_anim(const u32, const int, const fx32, const u16);
    void advance_anims();
    int scale_by_stick_mag(const int, const int);
    int scale_gravity_by_char_factor(const int);
    fx32 scale_by_char_factor(const fx32);
    void add_clamped(int *, const int, const int);
    int get_slope_decel(const int);
    void spawn_current_flow_particle(const Vector316f);
    int get_slope_angle(const int);
    void tilt_to_floor(const int);
    int snap_to_floor_along_line(Vector3 *, Vector3 *);
    int try_unused_cancel();
    int show_star_count_message();
    void disable_interaction();
    int is_falling_out_of_level();
    void update_camera_mode();
    void try_enter_camera_zoom_state();
    int try_enter_ending_from_zoom();
    void look_at_camera();
    int play_climb_step_sound();
    int play_climb_slide_sound();
    void spawn_climb_slide_particle();
    int push_apart_climbing_players();
    int try_fall_off_climb();
    void update_climb_turn(const u16);
    void update_shell_lean(const int);
    void split_speed_by_pitch(const int, int *, int *);
    void start_swim_attack();
    void update_swim_tilt();
    void update_swim_pitch();
    void update_swim_turn();
    int try_enter_water_jump_state();
    int update_swim_water_surface();
    void clamp_swim_height();
    void spawn_water_surface_effect(const int);
    void spawn_water_splash();
    int get_water_idle_vert_speed();
    int is_head_underwater();
    void update_water_camera();
    int update_swim_health();
    fx32 scale_swim_speed(const fx32);
    int check_ceiling_hit();
    int get_ceiling_grate_y();
    void update_ceiling_grate_move();
    void stop_moving();
    int has_ledge_wall();
    int check_ledge_hang_fall();
    int line_hits_actor_collider(Vector3 *, Vector3 *);
    int is_ledge_unstable();
    int find_ledge(const int, const int);
    int try_grab_ledge();
    int try_grab_ledge_behind();
    void drop_from_ledge();
    int is_hanging_from_ledge();
    int has_low_ceiling();
    int check_crouch_jump();
    int try_crouch_attack();
    void update_carry_walk_anim(const u32);
    int has_sleep_bubble();
    void fall_asleep();
    int check_wait_cancels(const int);
    int check_wake_up_input();
    void update_sleep_bubble();
    int update_wait_anim();
    void TurnAround();
    int check_ground_cancels(const int);
    int update_walking_speed();
    void tilt_body_walking(const int);
    void clear_braking();
    void start_braking();
    void update_run_dust();
    int update_ground_speed(const int, const int);
    int try_resume_mouthful();
    int add_to_held_obj_queue(dActor_c *);
    void spawn_egg();
    int has_swallowable_mouth_obj();
    int release_mouthful();
    int try_swallow_player(daPly_c *);
    int take_into_mouth(dActor_c *);
    void end_tongue(const int);
    void end_fire();
    void init_fire();
    void try_become_fire_yoshi();
    int is_vulnerable();
    int take_player_attack(daPly_c *, const u32);
    int is_open_to_attack_from(dActor_c *);
    int update_player_contact();
    void handle_attack_hit();
    int clash_attacks(daPly_c *, daPly_c *);
    void update_punch_kick_attack(const int);
    void spawn_attack_hit_effect(Vector3 *);
    void play_hurt_voice(const int);
    int take_damage(const int, const int);
    void check_hurt_land_frame();
    void update_hurt_knockback();
    void throw_swung_obj();
    int try_start_swing_player();
    int drop_held_object();
    int release_held_actor();
    int start_holding(dActor_c *);
    void start_scale_anim(const u8);
    void set_stomach_slide_attack_clsn();
    void set_slide_kick_attack_clsn();
    void set_sweep_kick_attack_clsn();
    void set_ground_pound_attack_clsn();
    void set_kick_attack_clsn();
    void set_second_punch_attack_clsn();
    void set_first_punch_attack_clsn();
    void set_punch_attack_clsn();
    void set_attack_clsn(const Vector3 *, const fx32, const fx32, const u32, const u32);
    void update_slide_steering();
    void tilt_body_butt_slide();
    int deflect_slide_off_wall();
    void start_punch_kick_step();
    int try_enter_dizzy_stars_state();
    void fall_off_climb();
    void knock_off_climbing_players();
    int begin_attack();
    void update_balloon_wobble(s16 *, s16 *);
    void end_balloon();
    int try_enter_wind_carry();
    void end_wings();
    int is_flying();
    void spawn_landing_run_dust();
    int get_landing_anim();
    int try_enter_crazed_crate_state(dActor_c *);
    void bounce_on_crazed_crate(const int);
    void update_yoshi_flutter();
    void play_jump_sound(const int);
    int check_air_cancels();
    void update_air_movement(const int, const int);
    void apply_quicksand_to_jump();
    int try_quicksand_jump();
    int try_mega_jump();
    int try_steep_jump();
    int check_fall_damage();
    void shake_camera_on_wario_landing();
    int was_state(void *);
    int update_grabbed_pose();
    void get_shadow_size(int *, int *);
    void update_player_matrices();
    void update_bone_matrices();
    int update_carry_hand_pose();
    void prepare_draw();
    void load_models_and_anims();
    void load_character_voices();
    void init_body_clsn();
    void update_bone_rotations();
    void reset_head_and_spine_rot();

    void update_anim_script();
    int is_sign_anim(unsigned int);
    void start_ending_fly();
    void start_walk();
    void start_opening_wake_up();
    int set_talk_look_target(Vector3 *);
    int hit_by_bowser_landing(unsigned char);
    int is_state_no_control();
    int try_start_character_intro();
    int start_shell_ride(daShl_c *);
    void update_mega_water_surface_effect();
    int start_swim_carry();
    int is_hanging_from_ceiling();
    void play_yoshi_wake_up_effect();
    int turn_into_yoshi_egg();
    int be_spit_out();
    int is_hidden_in_yoshi_mouth();
    int try_grabbed_by_wario(daPly_c *, int);
    void mark_hit_level_object();
    int bounce_off_player();
    void be_thrown(int, int, short);
    int grabbed_by(dActor_c *);
    int knock_back(int, int, int);
    void set_fire_breath_attack_clsn();
    int is_tornado_spinning();
    int get_owl_grip_state();
    void update_fly_motion();
    int is_spinning();
    void play_land_voice();
};

typedef char PlayerSizeMustBe0x768[sizeof(struct daPly_c) == 0x768 ? 1 : -1];
typedef char PlayerModelsSizeMustBe0x1d0[sizeof(daPly_c::Models) == 0x1d0 ? 1 : -1];
typedef char PlayerStateSizeMustBe0x18[sizeof(daPly_c::State) == 0x18 ? 1 : -1];

extern "C" daPly_c *da_ply_c_class_init();

#endif
