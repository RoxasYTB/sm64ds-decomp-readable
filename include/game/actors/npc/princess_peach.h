#ifndef DAPEACH_C_H
#define DAPEACH_C_H

#include "game/actor/game_actor.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/terrain_query_actor.h"

struct daPly_c;

struct daPeach_c : dActor_c {
    dExtAnmModel_c m_anm_model;
    dExtShadowModel_c m_shadow_model;
    dCcAc_c m_cylinder;
    dBgCh_Actr m_with_mesh_clsn;

    typedef int (daPeach_c::*state_func)();

    struct StateStep {
        state_func m_init_slot;
        state_func m_behavior_slot;
    };
    StateStep* m_state;
    s32 m_state_value;
    u32 m_fire_variant;
    daPly_c* m_talk_player;
    s16 m_look_vert_angle;
    s16 m_look_horz_angle;
    s16 m_target_look_vert_angle;
    s16 m_target_look_horz_angle;
    u8 m_talk_state;
    u8 m_pad369[0x3];

    virtual ~daPeach_c()
    { }

    virtual int init_resources();
    virtual int cleanup_resources();
    virtual int behavior();
    virtual int render();
    virtual void on_pending_destroy();

    int update_jump();
    int init_jump();
    int init_talk();
    int init_walk();
    int init_run();
    int update_run();
    int update_wait();
    int update_talk();
    int update_walk();
    int init_wait();

    void update_look_at();
    void update_ground_collision(dBgCh_Actr* collision);
    int is_touching_player();
    void update_model();
    void call_state_behavior();
    void call_state_init();
    void set_state(int state);
};

typedef char DaPeachCSizeMustBe0x36c[sizeof(daPeach_c) == 0x36c ? 1 : -1];

#endif
