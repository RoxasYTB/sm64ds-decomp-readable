#ifndef DAOBJTBOX_C_H
#define DAOBJTBOX_C_H

#include "game/actor/game_actor.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"

struct daObjTbox_c : dActor_c {
    dExtAnmModel_c m_anm_model;
    dCcAc_c m_cylinder;
    s32 m_state;
    u16 m_state_timer;
    u8 m_order;
    u8 m_is_last_chest;
    u8 mStarID;
    s8 m_tracked_star_id;
    u8 m_pad176[0x2];

    typedef void (daObjTbox_c::*StateFunc)();

    virtual ~daObjTbox_c()
    { }

    virtual int init_resources();
    virtual int cleanup_resources();
    virtual int Behavior();
    virtual int Render();

    void init_state0();
    void State0();
    void init_state1();
    void State1();
    void init_state2();
    void State2();

    void update_model_transform();
    void set_state(s32 state);
    void call_state_behavior();
};

typedef char DaObjTboxCSizeMustBe0x178[sizeof(daObjTbox_c) == 0x178 ? 1 : -1];

#endif
