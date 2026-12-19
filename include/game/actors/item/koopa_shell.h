#ifndef DASHL_C_H
#define DASHL_C_H

#include "base_types.h"
#include "game/actor/enemy.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/collision/hitbox_actor.h"

struct ShlState;

struct daShl_c : dEnemyBase_c {
    dCcAc_c mdCc_c;
    dBgCh_Actr mMeshClsn;
    dExtSimpleModel_c mModel;
    dExtShadowModel_c mShadowModel;
    dCcAc_c mdCc_c2;

    ShlState *mState;

    Vector3 mSpawnPos;
    s16 mSpawnAngleY;
    u8  pad_3be[0x2];
    daPly_c *mCarrier;

    u8  mModelIndex;
    u8  mVariant;

    u8  mDespawnTimer;
    u8  pad_3c7[0x1];
    s32 mParticleHandle_3c8;
    s32 mParticleHandle_3cc;
    s32 mParticleHandle_3d0;
    s32 mParticleHandle_3d4;
    s32 mSoundHandle;
    s32 mSoundID;

    virtual ~daShl_c() {}

    virtual s32  InitResources();
    virtual s32  CleanupResources();
    virtual s32  Behavior();
    virtual s32  Render();
    virtual void OnPendingDestroy();
    virtual int  OnYoshiTryEat();

    void VanishOnWater();
    void UpdateRideTrail();
    void HandlePlayerTouch();
    void UpdateModelAndShadow();
    int OnKicked(dActor_c *kicker);
    int OnJumpedOn(dActor_c *player);
    int St_Held_Main();
    int St_Held_Init();
    int St_Ridden_Main();
    int St_Ridden_Init();
    int St_Sliding_Main();
    int St_Sliding_Init();
    int St_Idle_Main();
    int St_Idle_Init();
    int SetState(ShlState *state);
};

typedef char daShl_c_size_must_be_0x3e0[sizeof(daShl_c) == 0x3e0 ? 1 : -1];

#endif
