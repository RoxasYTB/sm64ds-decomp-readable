#ifndef DABGSNMBDY_C_H
#define DABGSNMBDY_C_H

#include "game/actor/game_actor.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/path/path_cursor.h"

struct daBgSnmBdy_c : dActor_c {
    dExtSimpleModel_c mModel;
    dExtShadowModel_c mShadowModel;
    dCcAc_c mCylinder;
    dBgCh_Actr mWithMeshClsn;

    Vector3 mHomePos;
    s16 mHomeAngleX;
    s16 mHomeAngleY;
    s16 mHomeAngleZ;
    u8 mPad34e[0x2];
    Matrix4x3 mShadowMat;
    PathPtr mPath;
    s32 mPathNode;

    typedef int (daBgSnmBdy_c::*StateFunc)();

    struct StateEntry {
        StateFunc init;
        StateFunc behavior;
    };
    StateEntry *mState;
    daPly_c *mTalkPlayer;
    s32 mStateValue;
    s32 mRadius;
    u32 mSoundID;
    u16 mStateTimer;
    u8 mSubstate;
    u8 mPlayerReachedPath;
    u8 mUnusedTimer;
    u8 mPad3a5[0x3];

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
    int InitState5();
    int State5();

    int IsPlayerNearCenter();
    void UpdateRollAngle();
    int AdvancePath();
    int HurtPlayer();

    void UpdateGroundCollision(dBgCh_Actr *collision);
    void UpdateModel();
    void CallStateBehavior();
    void CallStateInit();

    void SetState(int state);

    virtual ~daBgSnmBdy_c() {}
};

typedef char daBgSnmBdy_c_size_must_be_0x3a8[
    sizeof(daBgSnmBdy_c) == 0x3a8 ? 1 : -1];

#endif
