#ifndef DAWANWAN_C_H
#define DAWANWAN_C_H

#include "base_types.h"
#include "game/actor/enemy.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/hitbox_actor_position.h"

struct daWanwan_c : dEnemyBase_c {
    dCcAcPos_c mdCcAcPos_c;
    dExtAnmModel_c mAnmModel;
    dExtShadowModel_c mShadowModel;
    dExtSimpleModel_c mLinkModels[7];
    dExtShadowModel_c mLinkShadows[7];

    Vector3 mLinkPos[7];

    Vector3 mLinkDelta[7];
    u8  pad_5cc[4];
    s32 mLinkFloorY[6];
    u8  pad_5e8[4];

    Vector3 mSpawnPos;
    s32 mChainExtension;
    u16 mActionTimer;
    u16 mSecretSound;
    s16 mUnusedAngle;
    s16 mTargetAngY;
    u8 mReleaseStep;
    u8 mChainBroken;
    u8  pad_606[2];
    s32 mStumpUniqueID;
    s32 mFenceUniqueID;
    s32 mState;
    u8  pad_614[4];
    s32 mReleaseSpeed;
    u8 mIsOnGround;
    u8  mWasOnGround;

    virtual ~daWanwan_c() {}

    int Behavior();
    int CleanupResources();
    int InitResources();
    int Render();

    void StateWaitInit();
    void StateWaitMain();
    void StateWalkInit();
    void StateWalkMain();
    void StateAttackInit();
    void StateAttackMain();
    void StateEscapeDemoInit();
    void StateEscapeDemoMain();
    void StateBombDamageInit();
    void StateBombDamageMain();
    void StateGiantDamageInit();
    void StateGiantDamageMain();
    void SetState(int i);
    void UpdateState();

    int TryStartReleaseCutscene();
    void PlayLandingEffects();
    void RestrictToChain();
    void HandleCylinderHit();
    void UpdateChainSegments();
    void CapChainToPivot();
    void PinChainToHead();
    void UpdateModelTransform();
};

typedef char daWanwan_c_size_must_be_0x620[sizeof(daWanwan_c) == 0x620 ? 1 : -1];

#endif
