#ifndef DASANBO_C_H
#define DASANBO_C_H

#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/terrain_query_actor.h"

struct daSanbo_c : dActor_c {
    typedef int (daSanbo_c::*StateFunc)();

    dExtSimpleModel_c mModel;
    dExtShadowModel_c mShadowModel;
    dCcAc_c mdCcAc_c;
    dBgCh_Actr mWithMeshClsn;
    Matrix4x3 mMatrix;

    Vector3 mRootPos;

    Vector3 mOffset;
    StateFunc *mStateFunctions;
    dActor_c *mHitActor;

    s32 mState;

    daSanbo_c *mPrevSegment;
    daSanbo_c *mNextSegment;
    u8  pad_398[0x8];

    s32 mParticle0;
    s32 mParticle1;

    u8 mInstantSprout;
    u8  pad_3a9[0x1];

    s16 mSegAngY;

    u8  mTimer;
    u8  pad_3ad[0x3];

    virtual ~daSanbo_c() {
    }

    virtual int   OnYoshiTryEat();
    virtual void OnTurnIntoEgg(daPly_c &player);
    virtual int   OnAimedAtWithEgg();

    int Behavior();
    int CleanupResources();
    int InitResources();
    int Render();
    void OnPendingDestroy();

    daSanbo_c *GetHead();
    void UnlinkSegment();
    int GetSegmentIndex();
    void PoofAndDestroy();
    int CalcShyAwayAngle(int x);
    void UpdateWanderYaw();
    void HandleAttacks();
    void UpdateFloorAndWalls(dBgCh_Actr *clsn);
    void UpdateModelAndShadow();
    int UpdateMegaKill();
    int EnterMegaKill();
    int UpdateStackedOnGrowingBody();
    int EnterStackedGrowing();
    int UpdateInMouth();
    int EnterInMouth();
    int UpdateKnockback();
    int EnterKnockback();
    int UpdateLeader();
    int EnterLeader();
    int UpdateStackedBody();
    int EnterStacked();
    void CallStateUpdate();
    void CallStateEnter();
    void ChangeState(int a);
};

typedef char daSanbo_c_size_must_be_0x3b0[sizeof(daSanbo_c) == 0x3b0 ? 1 : -1];

#endif
