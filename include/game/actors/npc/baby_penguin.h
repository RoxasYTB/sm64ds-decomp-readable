#ifndef DAPGBBY_C_H
#define DAPGBBY_C_H
#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/terrain_query_actor.h"

struct daPly_c;

struct daPgBby_c : dActor_c {
    typedef int (daPgBby_c::*StateFunc)();
    struct State {
        StateFunc enter;
        StateFunc update;
    };

    dExtAnmModel_c mAnmModel;
    dExtShadowModel_c mShadowModel;
    dCcAc_c mCylClsn;
    dBgCh_Actr mWithMeshClsn;

    Vector3 mSpawnPos;
    State *mState;
    daPly_c *mCarrier;

    dActor_c *mMother;
    s32 mStateId;
    u16 mRespawnTimer;
    u8  mSubState;

    void CheckRespawn();
    void CheckNearMother();
    void CheckDive();
    int  CheckCarrierContact();
    int GuardStepHeight();
    void UpdateFloorAndWalls(dBgCh_Actr *clsn);
    void UpdateModelAndShadow();
    int  StateSpatOutUpdate();
    int  StateSpatOutEnter();
    int  StateEatenUpdate();
    int  StateEatenEnter();
    int StateWalkToMotherUpdate();
    int StateWalkToMotherEnter();
    int StateHeldUpdate();
    int StateHeldEnter();
    int StateDiveUpdate();
    int StateDiveEnter();
    int StateKeepDistanceUpdate();
    int StateKeepDistanceEnter();
    void CallStateUpdate();
    void CallStateEnter();
    void ChangeState(int state);

    virtual s32  InitResources();
    virtual s32  CleanupResources();
    virtual s32  Behavior();
    virtual s32  Render();
    virtual void OnPendingDestroy();
    virtual s32  OnYoshiTryEat();
    virtual void OnTurnIntoEgg(daPly_c &player);

    virtual ~daPgBby_c() {}
};

typedef char daPgBby_c_size_must_be_0x370[sizeof(daPgBby_c) == 0x370 ? 1 : -1];

#endif
