#ifndef DENTOBJ_C_H
#define DENTOBJ_C_H
#include "base_types.h"

#define ENT_OBJ_PLAYER_SELECT 0
#define ENT_OBJ_RESULTS       1
#define ENT_OBJ_COURSE_SELECT 2

#ifdef __cplusplus

#include "game/framework/process_base.h"
#include "engine/particle/particle_effects.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_blended.h"
#include "engine/model/model_texture_pattern.h"
#include "engine/model/model_shadow.h"
#include "game/scene/versus_entry_mesh.h"

struct UnknownVsPlayer {
    enum MovementState {
        MOVE_IDLE = 0,
        MOVE_TO_SLOT,
        MOVE_WAIT_FOR_EXIT,
        MOVE_TURN_TO_EXIT,
        MOVE_AT_EXIT,
        MOVE_RUN_OFF_STAGE,
        MOVE_FINISHED,
        MOVE_CHOOSE_POSE,
        MOVE_WAIT_FOR_POSE_SOUND,
        MOVE_POSE_PARTICLES
    };

    enum AnimationState {
        ANIM_NONE = 0,
        ANIM_WALK_SOUNDS,
        ANIM_WAIT_FOR_NEXT,
        ANIM_WAIT_FOR_IDLE,
        ANIM_SLOW_GAIT,
        ANIM_FAST_GAIT
    };

    dExtBlendAnmModel_c m_model;
    dExtAnmModel_c m_animation;
    dExtAnmTexPat_c m_texture_sequence;
    dExtShadowModel_c m_shadow;
    s32 m_move_state;
    s32 m_anim_state;
    Vector3 m_position;
    Vector3 m_target_pos;
    Vector3 m_exit_pos;
    s32 m_speed;
    s32 m_max_speed;
    s32 m_vert_speed;
    s32 m_material_color;
    u32 m_particle_handle;
    s16 m_angle_y;
    u8 m_player_no;
    u8 m_in_air;
    u8 m_fell_off;
    u8 m_fell_off_this_frame;
    u8 m_wait_timer;
    u8 pad_157;

    UnknownVsPlayer();
    ~UnknownVsPlayer();

    void move_to_slot();
    void move_wait_for_exit();
    void move_turn_to_exit();
    void move_run_off_stage();
    void move_choose_pose();
    void move_wait_for_pose_sound();
    void move_pose_particles();
    void anim_walk_sounds();
    void anim_wait_for_next();
    void anim_wait_for_idle();
    void anim_slow_gait();
    void anim_fast_gait();
    void move_none();
    void anim_none();

    void go_to_exit(int exitX);
    int play_select_anim();
    void walk_to_slot(int target_x);
    int is_idle();
    int start_idle();

    int update_camera(Vector3* at, Vector3* pos);
    void start_run_off_stage();
    int is_at_exit();
    void restore_bone_translations();
    void render();

    void behavior();
    int init(unsigned char kind, unsigned char playerNo, int x);
};

typedef char UnknownVsPlayerSizeMustBe0x158[sizeof(UnknownVsPlayer) == 0x158 ? 1 : -1];

struct dEntObj_c : dBase_c {
    enum SceneState {
        STATE_IDLE = 0,
        STATE_WAIT_FOR_EXIT,
        STATE_RUN_OFF_STAGE
    };

    dPa_c m_particle;
    dExtSimpleModel_c m_model;
    dExtAnmModel_c m_anm_model;
    UnknownVsPlayer m_players[4];
    EntryMesh m_mesh;
    Vector3 m_cam_pos;
    Vector3 m_cam_target;
    u8 m_anim_active;
    u8 m_state;
    u8 m_focused_player;
    u8 m_player_count;
    u8 m_suspended;

    virtual ~dEntObj_c();
    virtual int init_resources();
    virtual int cleanup_resources();
    virtual int behavior();
    virtual int render();

    void send_players_to_exits();
    void stop_select_anim();

    int play_select_anim_when_idle(int playerNo);
    void walk_players_to_slots();
    void set_marker_position(int playerNo);
    int get_exit_x(int playerNo);
    int get_standing_x(int playerNo);
    void set_camera();
};

typedef char DEntObjCSizeMustBe0xf48[sizeof(dEntObj_c) == 0xf48 ? 1 : -1];

#endif

#endif
