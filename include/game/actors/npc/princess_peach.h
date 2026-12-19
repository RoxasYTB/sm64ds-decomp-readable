#ifndef DAPEACH_C_H
#define DAPEACH_C_H

#include "game/actor/game_actor.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/terrain_query_actor.h"

struct daPly_c;

struct daPeach_c : dActor_c {
    dExtAnmModel_c mAnmModel;
    dExtShadowModel_c mShadowModel;
    dCcAc_c mCylinder;
    dBgCh_Actr mWithMeshClsn;

    typedef int (daPeach_c::*StateFunc)();

    struct StateEntry {
        StateFunc init;
        StateFunc behavior;
    };
    StateEntry *mState;
    s32 mStateValue;
    u32 mFireVariant;
    daPly_c *mTalkPlayer;
    s16 mLookVertAngle;
    s16 mLookHorzAngle;
    s16 mTargetLookVertAngle;
    s16 mTargetLookHorzAngle;
    u8 mTalkState;
    u8 mPad369[0x3];

    virtual ~daPeach_c() {}

    virtual int InitResources();
    virtual int CleanupResources();
    virtual int Behavior();
    virtual int Render();
    virtual void OnPendingDestroy();

    int InitState0();
    int State0();
    int InitState1();
    int State1();
    int InitState2();
    int State2();
    int InitState3();
    int State3();
    int InitState4();
    int State4();

    void UpdateLookAt();
    void UpdateGroundCollision(dBgCh_Actr *collision);
    int IsTouchingPlayer();
    void UpdateModel();
    void CallStateBehavior();
    void CallStateInit();
    void SetState(int state);
};

typedef char daPeach_c_size_must_be_0x36c[
    sizeof(daPeach_c) == 0x36c ? 1 : -1];

#endif
