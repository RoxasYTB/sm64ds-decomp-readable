#ifndef DAJGM_C_H
#define DAJGM_C_H

#include "game/actor/game_actor.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_shadow.h"
#include "engine/model/model_texture_pattern.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/collision/terrain_query_actor.h"

struct daJgm_c;

typedef s32 (daJgm_c::*DaJgmStateHandler)();

struct DaJgmStateHandlers {
    DaJgmStateHandler enter;
    DaJgmStateHandler update;
};

typedef char DaJgmStateHandlers_size_must_be_0x10[
    sizeof(DaJgmStateHandlers) == 0x10 ? 1 : -1];

struct daJgm_c : dActor_c {
    dExtAnmModel_c mAnmModel;
    dExtSimpleModel_c mModel;
    dExtShadowModel_c               mShadowModel;
    dExtAnmTexPat_c mTextureSequence;
    dCcAcPos_c                mdCcAcPos_c;
    dBgCh_Actr                mWithMeshClsn;

    Matrix4x3                 mMatrix;
    DaJgmStateHandlers       *mStateHandlers;
    s32                       mState;
    Vector3 mSpawnPos;
    Vector3 mThrowPos;
    u32                       mSoundHandle;
    s32                       mBobOffsetY;
    s16                       mBobAngle;
    s16                       mAngVelY;
    u8                        mTimer;
    u8                        mTurnDir;
    u8                        pad_41e[0x2];

    virtual ~daJgm_c() {}

    virtual s32  InitResources();
    virtual s32  CleanupResources();
    virtual s32  Behavior();
    virtual s32  Render();
    virtual void OnPendingDestroy();
    virtual int  OnYoshiTryEat();
    virtual void OnTurnIntoEgg(daPly_c &player);
    virtual int  OnAimedAtWithEgg();

private:
    void EnterState();
    void UpdateState();
    void SetState(int state);

public:
    s32 EnterHoverState();
    s32 UpdateHoverState();
    s32 EnterThrowState();
    s32 UpdateThrowState();
    s32 EnterYoshiMouthState();
    s32 UpdateYoshiMouthState();
    s32 EnterSpitState();
    s32 UpdateSpitState();
    s32 EnterFallState();
    s32 UpdateFallState();

private:
    void UpdateModels();
    void UpdateWallAndWater(dBgCh_Actr &collision);
    void HandlePlayerCollision();
    void DieAndDropCoins();
    void UpdateFlight();
    int  TurnOffsetFromDist(int dist);
    int  CountSpinies();
    void UpdateHoverBob();
};

typedef char daJgm_c_size_must_be_0x420[
    sizeof(daJgm_c) == 0x420 ? 1 : -1];

#endif
