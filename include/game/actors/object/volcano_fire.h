#ifndef DAOBJ_VOLCANOCANNON_C_H
#define DAOBJ_VOLCANOCANNON_C_H

#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/collision/hitbox_actor.h"

struct daObj_volcanoCannon_c : dActor_c {
    typedef int (daObj_volcanoCannon_c::*StateFunc)();

    struct State {
        StateFunc init;
        StateFunc behavior;
    };

    dCcAc_c mCylinderClsn;
    State *mState;
    dActor_c *mSpawner;
    u16 mKillTimer;
    u8  pad_112[0x2];
    u32 mParticleID;
    s32 mKillPosY;

    virtual ~daObj_volcanoCannon_c();

    virtual int InitResources();
    virtual int CleanupResources();
    virtual int Behavior();

    void CheckPlayerHit();
    int ExecuteFly();
    int EnterFly();
    int ChangeState(State *state);
};

typedef char daObj_volcanoCannon_c_size_must_be_0x11c[
    sizeof(daObj_volcanoCannon_c) == 0x11c ? 1 : -1];

#endif
