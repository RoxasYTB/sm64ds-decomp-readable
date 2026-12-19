#ifndef KOOPA_H
#define KOOPA_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_blended.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/path/path_cursor.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"

struct daNknk_c : dEnemyBase_c {
    dCcAc_c         mdCc_c;
    dBgCh_Actr      mWithMeshClsn;
    dExtAnmModel_c mAnmModel;
    dExtShadowModel_c     mShadowModel;
    s32             mState;
    s32             mKoopaVariant;
    s32             mModelIndex;
    u8              mAnimIndex;
    u8              pad_399[3];
    Vector3 mHomePos;
    Vector3 mSafePos;
    daPly_c *mClosestPlayer;
    s32             mPlayerDist;
    s32             mAnimSpeed;
    s16             mAimAngle;
    s16             mTargetAngle;
    u16             mWalkState;
    u16             mTimer;
    u16             mTurnTimer;
    u16             mInvincibleTimer;
    u8              mTurning;
    u8              mFootstep;
    u8              mLandingDustTimer;
    u8              pad_3cf;

    virtual ~daNknk_c() {}

    virtual s32   OnYoshiTryEat();
    virtual void OnTurnIntoEgg(daPly_c &player);
    virtual s32   OnAimedAtWithEgg();

    int Behavior();
    int CleanupResources();
    int InitResources();
    void OnPendingDestroy();
    int Render();

    void KillOnWaterFloor();
    void SpawnLandingDust();
    void SpawnFootstepDust(unsigned int a1, unsigned int a2, unsigned int a3, unsigned short a4);
    void SetAnimByIndex(int idx);
    void SpawnBlueCoin();
    void UpdateStateNoShell();
    void UpdateStateWithShell();
    void BounceOffHurtPlayer();
    int DistToClosestPlayer();
    dActor_c *FindNearestShell();
    void DropShell();
    void HandleCollision();
    void SlideToStop(int limit);
    void TryStartRun();
    void UpdateWalkEnd();
    void UpdateWalk();
    void UpdateWalkStart();
    void UpdateClosestPlayer(int lim);
    void UpdateModelMatrixAndShadow();
    void UpdateWalkNoShell();
    void UpdateDive();
    void UpdateChaseShell();
    void WaitUntilGrounded();
    void UpdateShellSlide();
    void UpdateRun();
    void UpdateWalkWithShell();
    void UpdateWait();
};

typedef daNknk_c Koopa;

typedef char Koopa_size_must_be_0x3d0[sizeof(Koopa) == 0x3d0 ? 1 : -1];

#endif
