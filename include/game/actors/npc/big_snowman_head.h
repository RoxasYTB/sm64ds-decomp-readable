#ifndef DABGSNMHED_C_H
#define DABGSNMHED_C_H

#include "game/actor/game_actor.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_texture_pattern.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/terrain_query_actor.h"

struct daBgSnmHed_c : dActor_c {
    dExtSimpleModel_c m_model;
    dExtAnmTexPat_c m_texture_sequence;
    dCcAc_c m_cylinder;
    dBgCh_Actr m_with_mesh_clsn;

    typedef int (daBgSnmHed_c::*state_func)();

    struct StateStep {
        state_func m_init_slot;
        state_func m_behavior_slot;
    };
    StateStep* m_state;
    daPly_c* m_talk_player;
    s32 m_state_value;
    u8 m_substate;
    u8 m_state_timer;

    u8 m_body_arriving;
    u8 m_pad337;

    virtual ~daBgSnmHed_c();

    virtual int init_resources();
    virtual int cleanup_resources();
    virtual int behavior();
    virtual int render();
    virtual void on_pending_destroy();

    void update_model();
    int init_cry();
    int update_cry();
    int init_talk();
    int update_talk();
    int init_jump_on_body();
    int update_jump_on_body();
    int init_give_star();
    int update_give_star();
    void call_state_behavior();
    void call_state_init();
    void set_state(int state);
};

typedef char SnowmanHeadSizeMustBe0x338[sizeof(daBgSnmHed_c) == 0x338 ? 1 : -1];

#endif
