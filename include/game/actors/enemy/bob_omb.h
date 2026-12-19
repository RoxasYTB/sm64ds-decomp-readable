#ifndef DABMB_C_H
#define DABMB_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/model/model_shadow.h"
#include "engine/model/model_texture_srt.h"
#include "engine/collision/terrain_query_actor.h"

struct daBmb_c : dEnemyBase_c {
    dCcAc_c           mdCc_c;
    dBgCh_Actr                 mWithMeshClsn;
    dExtAnmModel_c mAnmModel;
    dExtShadowModel_c                  mShadowModel;

    daPly_c *mChasePlayer;

    daPly_c *mCarrier;

    Matrix4x3 mMatrix;
    Vector3 mHomePos;
    s32                          mCarryOff[3];

    s32                          mState;

    s32 mHurtDamage;
    u32                          mFuseSound;
    u16                          mTurnTimer;
    u16                          mFuse;

    u16                          mNoticeAngle;

    s16 mTargetAngY;
    s16 mHomeAngleY;
    u8                           mTurnCount;
    u8                           mShouldRender;
    u8                           mUnusedState;
    u8                           mVariant;

    u8 mDetonate;
    u8                           pad_3f7;
    u32                          mCarryParticle;
    u32                          mFuseParticle;

    virtual ~daBmb_c() {}

    virtual s32   OnYoshiTryEat();
    virtual void OnTurnIntoEgg(daPly_c &player);
    virtual s32   OnAimedAtWithEgg();

    int Behavior();
    int CleanupResources();
    int InitResources();
    int Render();

    void State0();
    void State1();
    void State3();
    int  State4();
    void State5();
    void State2();
    void BeginTurn();
    void UpdateState();
    void NoticePlayer();

    void BeginWalk();

    int UpdateFuse();
    void Throw();
    void PickUp(int);

    void UpdateShadow();
    int UpdateInertVariant();
    int UpdateEatenByYoshi();
    void ExplodeWhenFallenBelowHome();
    void CheckInteractions();
    void UpdateAttachedPose();

    void BeginCarried();
    void BeginThrown();
    void BeginRespawn();
    void LightFuse(unsigned int);
    void Explode();
    void ChaseClosestPlayer();
};

typedef char daBmb_c_size_must_be_0x400[sizeof(daBmb_c) == 0x400 ? 1 : -1];

#endif
