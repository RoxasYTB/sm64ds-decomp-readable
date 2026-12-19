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

struct VsEntryPlayer {
    enum EntryMoveState {
        MOTION_IDLE = 0,
        MOTION_TO_SLOT,
        MOTION_WAIT_FOR_EXIT,
        MOTION_TURN_TO_EXIT,
        MOTION_AT_EXIT,
        MOTION_RUN_OFF_STAGE,
        MOTION_FINISHED,
        MOTION_CHOOSE_POSE,
        MOTION_WAIT_POSE_SOUND,
        MOTION_POSE_PARTICLES
    };

    enum EntryAnimPhase {
        ANIMATION_NONE = 0,
        ANIMATION_WALK_SOUNDS,
        ANIMATION_WAIT_NEXT,
        ANIMATION_WAIT_IDLE,
        ANIMATION_SLOW_GAIT,
        ANIMATION_FAST_GAIT
    };

    dExtBlendAnmModel_c m_model;
    dExtAnmModel_c m_animation;
    dExtAnmTexPat_c m_texture_sequence;
    dExtShadowModel_c m_shadow;
    s32 m_move_state;
    s32 m_anim_state;
    FxVec3 m_position;
    FxVec3 m_target_pos;
    FxVec3 m_exit_pos;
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

    VsEntryPlayer();
    ~VsEntryPlayer();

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

    int update_camera(FxVec3* at, FxVec3* pos);
    void start_run_off_stage();
    int is_at_exit();
    void restore_bone_translations();
    void render();

    void behavior();
    int init(unsigned char kind, unsigned char player_no, int x);
};

typedef char UnknownVsPlayerSizeMustBe0x158[sizeof(VsEntryPlayer) == 0x158 ? 1 : -1];

struct dEntObj_c : dBase_c {
    enum SceneMode {
        STATE_IDLE = 0,
        STATE_WAIT_FOR_EXIT,
        STATE_RUN_OFF_STAGE
    };

    dPa_c m_particle;
    dExtSimpleModel_c m_model;
    dExtAnmModel_c m_anm_model;
    VsEntryPlayer m_players[4];
    VsEntryMesh m_mesh;
    FxVec3 m_cam_pos;
    FxVec3 m_cam_target;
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

    int play_select_anim_when_idle(int player_no);
    void walk_players_to_slots();
    void set_marker_position(int player_no);
    int get_exit_x(int player_no);
    int get_standing_x(int player_no);
    void set_camera();
};

typedef char DEntObjCSizeMustBe0xf48[sizeof(dEntObj_c) == 0xf48 ? 1 : -1];

#endif

#endif
