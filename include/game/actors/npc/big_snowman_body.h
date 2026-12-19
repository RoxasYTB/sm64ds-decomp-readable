#ifndef DABGSNMBDY_C_H
#define DABGSNMBDY_C_H

#include "game/actor/game_actor.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/path/path_cursor.h"

struct daBgSnmBdy_c : dActor_c {
    dExtSimpleModel_c m_model;
    dExtShadowModel_c m_shadow_model;
    dCcAc_c m_cylinder;
    dBgCh_Actr m_with_mesh_clsn;

    Vector3 m_home_pos;
    s16 m_home_angle_x;
    s16 m_home_angle_y;
    s16 m_home_angle_z;
    u8 m_pad34_e[0x2];
    Matrix4x3 m_shadow_mat;
    PathPtr m_path;
    s32 m_path_node;

    typedef int (daBgSnmBdy_c::*state_func)();

    struct StateEntry {
        state_func m_init_slot;
        state_func m_behavior_slot;
    };
    StateEntry* m_state;
    daPly_c* m_talk_player;
    s32 m_state_value;
    s32 m_radius;
    u32 m_sound_id;
    u16 m_state_timer;
    u8 m_substate;
    u8 m_player_reached_path;
    u8 m_unused_timer;
    u8 m_pad3_a5[0x3];

    virtual int init_resources();
    virtual int cleanup_resources();
    virtual int behavior();
    virtual int render();
    virtual void on_pending_destroy();

    int init_state0();
    int state0();
    int init_state1();
    int state1();
    int init_state2();
    int state2();
    int init_state3();
    int state3();
    int init_state4();
    int state4();
    int init_state5();
    int state5();

    int is_player_near_center();
    void update_roll_angle();
    int advance_path();
    int hurt_player();

    void update_ground_collision(dBgCh_Actr* collision);
    void update_model();
    void call_state_behavior();
    void call_state_init();

    void set_state(int state);

    virtual ~daBgSnmBdy_c()
    { }
};

typedef char DaBgSnmBdyCSizeMustBe0x3a8[sizeof(daBgSnmBdy_c) == 0x3a8 ? 1 : -1];

#endif
