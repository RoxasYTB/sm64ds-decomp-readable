#ifndef DAMENBO_C_H
#define DAMENBO_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/collision/terrain_query_actor.h"

struct daMenbo_c : dEnemyBase_c {
    typedef int (daMenbo_c::*StateFn)();

    dCcAcPos_c    mdCcAcPos_c;
    dBgCh_Actr                 mWithMeshClsn;
    dExtAnmModel_c mAnmModel;
    StateFn *mState;

    Vector3 mAnchorPos;

    u32 mRippleParticles[4];

    s32 mAnimLoops;

    u16 mTurnTimer;

    u16 mSpeedHoldTimer;

    u16 mWanderTimer;
    s16 mTargetAngleY;

    u8 mOnWater;

    u8 mChaseLatch;
    u8 mFarLatch;
    u8 mWallLatch;
    u8 mProbeLatch;

    u8 mDeathTumble;
    u8  pad_3a2[0x2];

    s32 mAnimSpeed;

    s32 mFloorY;

    s32 mSurfaceY;

    virtual ~daMenbo_c();

    virtual s32   OnYoshiTryEat();
    virtual void OnTurnIntoEgg(daPly_c &player);
    virtual s32   OnAimedAtWithEgg();

    int Behavior();
    int CleanupResources();
    int InitResources();
    void OnPendingDestroy();
    int Render();
    void UpdateLegRipples();
    void HandleContact();
    void UpdateSurfaceY();
    int UpdateChaseTarget();

    int St_Idle_Main();
    int St_Idle_Init();
    int St_Patrol_Main();
    int St_Patrol_Init();
    int St_WaterRest_Main();
    int St_WaterRest_Init();
    int St_WaterChase_Main();
    int St_WaterChase_Init();
    int SetState(StateFn *state);
    void UpdateModelMatrix();
};

typedef char daMenbo_c_size_must_be_0x3b0[sizeof(daMenbo_c) == 0x3b0 ? 1 : -1];

#endif
