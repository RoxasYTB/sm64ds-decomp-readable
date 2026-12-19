#ifndef DABOMBKING_C_H
#define DABOMBKING_C_H

#include "base_types.h"

#ifdef __cplusplus

#include "game/actor/enemy.h"
#include "engine/model/model_blended.h"
#include "engine/model/model_common.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"

struct daPly_c;

struct daBombking_c : dEnemyBase_c {
    virtual ~daBombking_c();

    dBgCh_Actr mWithMeshClsn;
    dExtBlendAnmModel_c mBlendAnmModel;
    dCcAcPos_c mdCcAcPos_c;
    dCcAcPos_c mdCcAcPos_c2;
    dExtCommonModel_c mCommonModel;
    dExtShadowModel_c mShadowModel;

    typedef int (daBombking_c::*StateFunction)();
    StateFunction *mState;

    s32 mSpawnedId[2];
    u8  mSpawnedThrown[2];
    u8  pad_42e[0x2];
    daPly_c *mTalkingPlayer;
    Matrix4x3 mShadowMtx;
    u8  pad_464[0x30];
    daPly_c *mHeldActor;
    u8  mUnusedAlpha;
    u8  mActionStep;
    u8  pad_49a[0x2];
    s32 mSpawnSlot;
    s32 mPhase;
    Matrix4x3 mHoldMtx;
    Vector3 mArenaPos;
    Vector3 mHomePos;

    Vector3 mThrowPos;
    s16 mInitAngleY;
    s16 mTargetAngY;
    s32 mAnimSpeed;
    s32 mHealth;

    u8 mThrowCooldown;

    u8 mSoundCooldown;
    u8  mMusicLayer3;
    s8 mStarTracked;
    u8  mIntroTalked;
    u8  mStarID;
    u8 mMusicLayer3Timer;
    u8  pad_50b[0x1];

    virtual s32   OnAimedAtWithEgg();

    int Behavior();
    int CleanupResources();
    int InitResources();
    void OnPendingDestroy();
    int Render();

    int CheckKnockbackHit();
    void DetonateSpawnedBombs();
    int TickDefeated();
    int EnterDefeated();
    int TickWalkHome();
    int EnterWalkHome();
    int TickThrowPlayer();
    int EnterThrowPlayer();
    int TickCarryPlayer();
    int EnterCarryPlayer();
    int TickGrabPlayer();
    int EnterGrabPlayer();
    int TickGetUp();
    int EnterGetUp();
    int TickKnockback();
    int EnterKnockback();
    int TickDamaged();
    int EnterDamaged();
    int TickHomeTalk();
    int EnterHomeTalk();
    int TickReturnHome();
    int EnterReturnHome();
    int TickBounceOffHill();
    int EnterBounceOffHill();
    int TickThrown();
    int EnterThrown();
    int TickHeldByPlayer();
    int EnterHeldByPlayer();
    int TickThrowBomb();
    int EnterThrowBomb();
    int TickChase();
    int EnterChase();
    int TickActivate();
    int EnterActivate();
    int TickIntroTalk();
    int EnterIntroTalk();
    int TickInactive();
    int EnterInactive();
    void UpdateShadow();
    void ShakeScreen(int strength);
    int KingBobOmb_SetState(void *rec);
    void UpdateHandMatrix();
    void AttachHeldPlayer();
};

typedef char daBombking_c_size_must_be_0x50c[sizeof(daBombking_c) == 0x50c ? 1 : -1];

#endif

#endif
