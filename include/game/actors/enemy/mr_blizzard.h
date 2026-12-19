#ifndef DASNOWMAN_C_H
#define DASNOWMAN_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"

struct daSnowman_c : dEnemyBase_c {
    struct State {
        int (daSnowman_c::*enter)();
        int (daSnowman_c::*execute)();

        State(int (daSnowman_c::*enterFn)(), int (daSnowman_c::*executeFn)())
            : enter(enterFn), execute(executeFn) {}
    };

    dCcAcPos_c mdCcAcPos_c;
    dBgCh_Actr mWithMeshClsn;
    dExtAnmModel_c mAnmModel;
    dExtShadowModel_c mShadowModel;
    Matrix4x3 mShadowMatrix;

    Matrix4x3 mCapMatrix;
    State *mState;

    u32 mSnowballID;
    s32 mCapUniqueID;
    u8  pad_404[0x4];

    s32 mStep;
    s32 mClosestPlayerIdx;
    s32 mTimer;
    s16 mInitAngleY;
    u8  pad_416[0x2];
    s32 mPathId;
    s32 mType;
    s32 mPathNodeCount;
    s32 mPathNodeIndex;
    u8  pad_428[0xc];
    Vector3 mHandPos;
    Vector3 mCapPos;
    Vector3 mHomePos;
    s32 mHopStep;
    s32 mSinkOffsetY;
    u32 mParticleID1;
    u32 mParticleID2;

    u8  mDeathSound;

    u8  mCapPhase;
    u8  pad_46a[0x2];

    virtual ~daSnowman_c();

    virtual s32   OnAimedAtWithEgg();

    int Behavior();
    int CleanupResources();
    int InitResources();
    void OnPendingDestroy();
    int Render();

    void ReleaseHeldObjects();
    void RotateTowardPlayer(int idx);
    void CheckAttacks();
    int FindClosestPlayerDist();
    int StateMeltExecute();
    int StateMeltEnter();
    int StateDeathExecute();
    int StateDeathEnter();
    int StateBurrowExecute();
    int StateBurrowEnter();
    int StateThrowSnowballExecute();
    int StateThrowSnowballEnter();
    int StateSpawnSnowballExecute();
    int StateSpawnSnowballEnter();
    int StateRotateExecute();
    int StateRotateEnter();
    int StateRiseFromGroundExecute();
    int StateRiseFromGroundEnter();
    int StateHideUnhideExecute();
    int StateHideUnhideEnter();
    int StateHopExecute();
    int StateHopEnter();
    int StateWalkExecute();
    int StateWalkEnter();
    int SetState(State *state);
    void UpdateModelMatrices();
};

typedef char daSnowman_c_size_must_be_0x46c[sizeof(daSnowman_c) == 0x46c ? 1 : -1];

#endif
