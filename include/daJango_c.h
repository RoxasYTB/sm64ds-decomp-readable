#ifndef DAJANGO_C_H
#define DAJANGO_C_H

#include "types.h"

#include "dEnemyBase_c.h"
#include "dExtBlendAnmModel_c.h"
#include "dExtAnmModel_c.h"
#include "dCcAc_c.h"
#include "PathPtr.h"
#include "dExtShadowModel_c.h"
#include "dBgCh_Actr.h"

struct daJango_c : dEnemyBase_c {
    dCcAc_c           mdCcAc_c1;
    dCcAc_c           mdCcAc_c2;
    dBgCh_Actr                 mWithMeshClsn;
    dExtBlendAnmModel_c mBlendAnmModel;
    dExtShadowModel_c                  mShadowModel;

    Matrix4x3 mShadowMat;

    Matrix4x3 mHeldMat;

    void                        *mState;

    Vector3 mPathNodePos;

    s32 mStateParam;

    s32 mLeaveDelay;

    u16                          mTimer;

    u8 mRiseToFarNode;

    u8                           mHitPlayer;

    u8                           mSilverStarFlag;
    u8  pad_449[0x1];

    s16                          mTargetAngleY;
    s32                          mHeldActorID;

    Vector3 mHeldPos;
    u8  pad_45c[0x4];

    s32 mPathPickTick;
    s32                          mPathId;

    s32                          mCarriedItem;

    s32                          mHeldItemParam;

    s32                          mPathNodeCount;
    s32                          mPathNodeIndex;
    u8  pad_478[0xc];
    Vector3 mSpawnPos;

    virtual ~daJango_c() {}

    virtual s32   OnAimedAtWithEgg();

    int Behavior();
    int CleanupResources();
    int InitResources();
    void OnPendingDestroy();
    int Render();

    void UpdateCircleVelocity();
    int ChangeTarget();
    int HandleCylinderHit();
    int UpdateRiseState();
    int EnterRiseState();
    int UpdateHurtState();
    int EnterHurtState();
    int EnterSwoopState();
    int UpdateSwoopState();
    int UpdateCircleState();
    int EnterCircleState();
    int UpdateFlyPathState();
    int EnterFlyPathState();
    int ChangeState(void *p);
    void UpdateModelAndShadow();
};

typedef char Klepto_size_must_be_0x490[sizeof(daJango_c) == 0x490 ? 1 : -1];

#endif
