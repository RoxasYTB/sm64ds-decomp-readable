#ifndef DAKRPA_C_H
#define DAKRPA_C_H

#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"
#include "game/actor/game_actor.h"

struct daKrpa_c;
typedef void (daKrpa_c::*da_krpa_state_method)();

struct DaKrpaState {
    da_krpa_state_method m_init_slot;
    da_krpa_state_method m_behavior_slot;
};

typedef char DaKrpaStateSizeMustBe0x10[sizeof(DaKrpaState) == 0x10 ? 1 : -1];

struct DaKrpaFrameController {
    u32 loop_mode;
    const u32* frame_table;
    u32 frame_count;
    u32 frame_index;

    void set_frames(const u32* frame_table, u32 frame_count, u32 loop_mode);
    u32 next_frame();
};

typedef char DaKrpaFrameControllerSizeMustBe0x10[sizeof(DaKrpaFrameController) == 0x10 ? 1 : -1];

struct daKrpa_c : dActor_c {
    dExtAnmModel_c m_anm_model;
    dExtShadowModel_c m_shadow_model;
    dCcAcPos_c md_cc_ac_pos_c;
    dBgCh_Actr m_with_mesh_clsn;
    Mat4x3 m_matrix;
    DaKrpaFrameController m_frame_controller;
    DaKrpaState* m_state_methods;
    s32 m_state_index;
    daPly_c* m_player;

    fx32 m_ground_distance;
    u8 m_state_timer;
    u8 pad_3ad[0x3];

    virtual ~daKrpa_c()
    { }

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 behavior();
    virtual s32 render();
    virtual void on_pending_destroy();
    virtual int on_yoshi_try_eat();

    void handle_player_hit();
    void track_closest_player();
    void update_model_and_shadow();
    int execute_knocked_away();
    int enter_knocked_away();
    int execute_eaten();
    int enter_eaten();
    int execute_spit();
    int enter_spit();
    int execute_idle();
    int enter_idle();
    void execute_state();
    void enter_state();
    void change_state(int state);
};

typedef char DaKrpaCSizeMustBe0x3b0[sizeof(daKrpa_c) == 0x3b0 ? 1 : -1];

#endif
