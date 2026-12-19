#ifndef DAOBJTBOX_C_H
#define DAOBJTBOX_C_H

#include "game/actor/game_actor.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"

struct daObjTbox_c : dActor_c {
    dExtAnmModel_c mAnmModel;
    dCcAc_c mCylinder;
    s32 mState;
    u16 mStateTimer;
    u8 mOrder;
    u8 mIsLastChest;
    u8 mStarID;
    s8 mTrackedStarID;
    u8 mPad176[0x2];

    typedef void (daObjTbox_c::*StateFunc)();

    virtual ~daObjTbox_c() {}

    virtual int InitResources();
    virtual int CleanupResources();
    virtual int Behavior();
    virtual int Render();

    void InitState0();
    void State0();
    void InitState1();
    void State1();
    void InitState2();
    void State2();

    void UpdateModelTransform();
    void SetState(s32 state);
    void CallStateBehavior();
};

typedef char daObjTbox_c_size_must_be_0x178[sizeof(daObjTbox_c) == 0x178 ? 1 : -1];

#endif
