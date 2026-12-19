#ifndef DABAKUBAKU_C_H
#define DABAKUBAKU_C_H

#include "game/game_common.h"
#include "base_types.h"
#include "game/actor/enemy.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"

struct daBakubaku_c : dEnemyBase_c {
    typedef int (daBakubaku_c::*StateFn)();
    struct State {
        StateFn enter;
        StateFn main;
    };

    dCcAcPos_c  mBodyClsn;
    dCcAcPos_c  mHeadClsn;
    dBgCh_Actr  mWithMeshClsn;
    dExtAnmModel_c mAnmModel;
    State      *mState;
    dExtShadowModel_c mShadowModel;
    Matrix4x3   mShadowMat;
    Vector3 mSpawnPos;
    Vector3 mTargetPos;
    s32         mLungePhase;
    u8          mMouthOpen;
    u8          mUnusedFlag;
    u16         mChaseCooldown;
    s32         mSplashParticle;
    s16         mAngTarget;
    u8          pad_432[2];
    s32         mDiveStartY;

    virtual s32  InitResources();
    virtual s32  CleanupResources();
    virtual s32  Behavior();
    virtual s32  Render();
    virtual void OnPendingDestroy();
    virtual int  OnAimedAtWithEgg();

    virtual ~daBakubaku_c() {}

    int SetState(void *state);

    int EnterWander();
    int ExecuteWander();
    int EnterPause();
    int ExecutePause();
    int EnterChase();
    int ExecuteChase();
    int EnterSurface();
    int ExecuteSurface();
    int EnterDive();
    int ExecuteDive();
    int ShouldReturnHome();
    int FindChaseTarget();
    void HandleCylinderHit();
    void UpdateModelMatrix();
};

typedef char daBakubaku_c_size_must_be_0x438[sizeof(daBakubaku_c) == 0x438 ? 1 : -1];

#endif
