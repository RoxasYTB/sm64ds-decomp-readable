#ifndef DACHAIR_C_H
#define DACHAIR_C_H

#include "game/actor/game_actor.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/collision/terrain_query_actor.h"

struct daChair_c : dActor_c {
    dExtSimpleModel_c mModel;
    dExtShadowModel_c mShadowModel;
    Matrix4x3 mShadowMat;
    dCcAcPos_c mCylinder;
    dBgCh_Actr mWithMeshClsn;

    s32 mState;
    u32 mTargetID;
    Vector3 mHomePos;
    Vector3 mClsnOffset;
    s16 mStateValue0;
    s16 mStateValue1;
    s16 mStateValue2;
    u16 mStateTimer;
    u16 mActionTimer;
    s16 mTargetAngle;
    s16 *mTrackedAngle;

    virtual ~daChair_c() {}

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();

    void State0();
    void State1();
    void State2();
    void State3();

    int ApproachStateValue(s16 *value, s16 *velocity, s32 target, s16 threshold, s16 acceleration,
                           s16 multiplier);
    void Break();
    void UpdateModel();
};

typedef char daChair_c_size_must_be_0x3a8[sizeof(daChair_c) == 0x3a8 ? 1 : -1];

#endif
