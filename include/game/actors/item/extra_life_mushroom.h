#ifndef DA1UP_C_H
#define DA1UP_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_simple.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"

enum da1up_MushroomType {
    MUSHROOM_POP_OUT_DRIFT = 0,
    MUSHROOM_POP_OUT_FLEE = 1,
    MUSHROOM_WAIT_THEN_ACCELERATE = 2,
    MUSHROOM_STATIONARY = 3,
    MUSHROOM_WAIT_THEN_FACE_AWAY = 4,
    MUSHROOM_HIDDEN_FLEE = 5,
    MUSHROOM_TRIGGER_FOR_5 = 6,
    MUSHROOM_HIDDEN_CHASE = 7,
    MUSHROOM_TRIGGER_FOR_7 = 8,
    MUSHROOM_SPAWNER = 9,
    MUSHROOM_RISE_THEN_POP_OUT = 10,
    MUSHROOM_SPIN_TRIGGER_FOR_5 = 11,
    MUSHROOM_SPIN_TRIGGER_FOR_7 = 12,
    MUSHROOM_FALL_THEN_WAIT = 13
};

struct da1up_c : dEnemyBase_c {
    dCcAc_c           mdCcAc_c;
    dBgCh_Actr                 mWithMeshClsn;
    dExtSimpleModel_c mModel;
    dExtShadowModel_c                  mShadowModel;

    Vector3 mSpawnPos;
    s32                          mMushroomType;

    s32                          mState;

    u16                          mStateFrames;

    u8                           mShown;
    u8                           mBlinkOn;

    s32                          mUnlockCount;

    u32                          mParticleID;

    virtual ~da1up_c();

    virtual s32   InitResources();
    virtual s32   CleanupResources();
    virtual s32   Behavior();
    virtual s32   Render();
    virtual void  OnPendingDestroy();
    virtual s32   OnYoshiTryEat();
    virtual void OnTurnIntoEgg(daPly_c &player);

    void UpdateTrailEffect();
    void OpenToYoshiTongue();
    void UpdatePhysics();
    void SteerTowardPlayer();
    daPly_c *GetTouchingPlayer();
    void UpdateShown(int range);
    int UpdateExpiryCountdown(int n);
    void CollectOnTouch();
    void UpdateLaunchArc();
    void UpdateModelAndShadow();
    void UnlockTargetAndRemove(int target, daPly_c *player);
    void UpdateFallThenWait();
    void UpdateRiseThenPopOut();
    void UpdateSpawner();
    void UpdateSpinTriggerFor7();
    void UpdateTriggerFor7();
    void UpdateHiddenChase();
    void UpdateSpinTriggerFor5();
    void UpdateTriggerFor5();
    void UpdateHiddenFlee();
    void UpdateWaitThenFaceAway();
    void UpdateStationary();
    void AccelerateOnGround();
    void UpdateWaitThenAccelerate();
    void WalkAwayFromPlayer();
    void UpdatePopOutFlee();
    void UpdatePopOutDrift();
};

typedef char da1up_c_size_must_be_0x398[sizeof(da1up_c) == 0x398 ? 1 : -1];

#endif
