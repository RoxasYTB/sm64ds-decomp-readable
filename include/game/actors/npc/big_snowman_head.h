#ifndef DABGSNMHED_C_H
#define DABGSNMHED_C_H

#include "game/actor/game_actor.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_texture_pattern.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/terrain_query_actor.h"

struct daBgSnmHed_c : dActor_c {
    dExtSimpleModel_c mModel;
    dExtAnmTexPat_c mTextureSequence;
    dCcAc_c mCylinder;
    dBgCh_Actr mWithMeshClsn;

    typedef int (daBgSnmHed_c::*StateFunc)();

    struct StateEntry {
        StateFunc init;
        StateFunc behavior;
    };
    StateEntry *mState;
    daPly_c *mTalkPlayer;
    s32 mStateValue;
    u8 mSubstate;
    u8 mStateTimer;

    u8 mBodyArriving;
    u8 mPad337;

    virtual ~daBgSnmHed_c();

    virtual int InitResources();
    virtual int CleanupResources();
    virtual int Behavior();
    virtual int Render();
    virtual void OnPendingDestroy();

    void UpdateModel();
    int InitState0();
    int State0();
    int InitState1();
    int State1();
    int InitState2();
    int State2();
    int InitState3();
    int State3();
    void CallStateBehavior();
    void CallStateInit();
    void SetState(int state);
};

typedef char SnowmanHead_size_must_be_0x338[sizeof(daBgSnmHed_c) == 0x338 ? 1 : -1];

#endif
