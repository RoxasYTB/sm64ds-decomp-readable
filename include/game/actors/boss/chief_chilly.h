#ifndef DAKING_DONKETU_C_H
#define DAKING_DONKETU_C_H

#include "base_types.h"

#ifdef __cplusplus

#include "game/actor/enemy.h"
#include "engine/model/model_shadow.h"
#include "engine/model/model_blended.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/collision/hitbox_actor_position.h"

struct daKing_Donketu_c : dEnemyBase_c {
    dCcAcPos_c mdCcAcPos_c;
    dBgCh_Actr mWithMeshClsn;

    dExtBlendAnmModel_c mBlendAnmModel;

    struct State {
        int (daKing_Donketu_c::*enter)();
        int (daKing_Donketu_c::*update)();
    };

    void *mState;
    dExtShadowModel_c mShadowModel;

    Matrix4x3 mShadowMtx;

    Vector3 mSpawnPos;

    daPly_c *mTalkPlayer;

    Vector3 mWaypointsA[8];
    Vector3 mWaypointsB[8];

    Vector3 mEdgePos;

    s32 mStateScratch;

    s32 mJumpCount;

    s32 mStepBoneIdx;

    s32 mCoinsSpawned;

    u8  mWaypointCursor;

    u8 mLandedWaypoint;

    s16 mTargetAngle;

    u8  mPhase;

    u8  mNoGroundAhead;

    u8 mEdgeRecovered;

    u8  mHitsRemaining;

    u16 mHitCooldown;
    u8  pad_4ce[0x2];

    s32 mStateParam;

    Vector3 mFootPos[2];

    Vector3 mGroundMissPos;

    u32 mParticleId0;
    u32 mParticleId1;

    u32 mSoundHandle;

    virtual ~daKing_Donketu_c();

    virtual s32   OnAimedAtWithEgg();

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void OnPendingDestroy();

    void RenewLoopedParticles();
    int EnterFirstWaypointHop();
    void SpawnLandingEffects(int strength);
    void SpawnHitParticles(dActor_c *b);
    s32 HandleHit();
    int UpdateDefeat();
    int EnterDefeat();
    int UpdateDefeatCutscene3();
    int EnterDefeatCutscene3();
    int UpdateDefeatCutscene2();
    int EnterDefeatCutscene2();
    int UpdateDefeatCutscene1();
    short EnterDefeatCutscene1();
    int UpdateJumpEnd();
    int EnterJumpEnd();
    int UpdateLeapToSpawn();
    int EnterLeapToSpawn();
    int UpdateWaypointHop();
    int EnterWaypointHop();
    int UpdateFirstWaypointHop();
    int UpdateDefeatFall();
    int EnterDefeatFall();
    int UpdateEdgeWobble();
    int EnterEdgeWobble();
    int UpdateKnockedOffEdge();
    int EnterKnockedOffEdge();
    int UpdateHitReaction();
    int EnterHitReaction();
    int UpdateTurnToSpawn();
    int EnterTurnToSpawn();
    int UpdateChase();
    int EnterChase();
    int UpdateIntroTalkEnd();
    int EnterIntroTalkEnd();
    int UpdateIntroTalk();
    int EnterIntroTalk();
    void UpdateModelAndShadow();
};

typedef char daKing_Donketu_c_size_must_be_0x504[
    sizeof(daKing_Donketu_c) == 0x504 ? 1 : -1];

#endif

#endif
