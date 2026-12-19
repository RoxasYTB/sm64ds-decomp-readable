#ifndef DAFPKN_C_H
#define DAFPKN_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_simple.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/collision/terrain_query_actor.h"

struct daFPkn_c : dEnemyBase_c {
    dExtAnmModel_c mAnmModel;
    dCcAc_c           mdCcAc_c;
    dCcAcPos_c    mdCcAcPos_c;
    s32                          mRespawnMode;
    s32                          mState;
    s32                          mGroupLeaderID;

    s32                          mMarkedMemberID;
    Vector3                      mClsnOffset;
    s32                          mScale;
    s32                          mClsnRadiusFactor;
    s32                          mClsnHeightFactor;
    s32                          mMaxScale;
    s32                          mScaleRate;
    s16                          mSpinSpeed;
    u8                           mGroupAliveCount;
    u8                           mGroupDefeatedCount;
    u8                           mEmerged;
    u8                           mSpinCount;
    u8                           mSuppressDeathReward;
    u8                           mStarID;
    u8                           mAlive;
    s8                           mStarMarkerIdx;
    u8  pad_222[0x2];
    s32                          mParticleHandle1;
    s32                          mParticleHandle2;

    virtual ~daFPkn_c();

    virtual s32   OnYoshiTryEat();
    virtual void OnTurnIntoEgg(daPly_c &player);
    virtual s32   OnAimedAtWithEgg();

    int Behavior();
    int CleanupResources();
    int InitResources();
    int Render();

    void SpawnDeathSmoke();
    void SpawnDeathBurst();
    void OnGroupMemberDefeated();
    void UpdateClsnOffset();
    void CheckClsnHits();
    void StateGrow();
    void StateSpit();
    void StateWait();
    int  StateInit();
};

typedef char daFPkn_c_size_must_be_0x22c[sizeof(daFPkn_c) == 0x22c ? 1 : -1];

#endif
