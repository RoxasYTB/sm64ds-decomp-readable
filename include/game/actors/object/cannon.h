#ifndef DACNN_C_H
#define DACNN_C_H

#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/model/model_simple.h"
#include "engine/collision/hitbox_actor.h"

struct daPly_c;

struct daCnn_c : dActor_c {
    dExtSimpleModel_c mModel;
    dCcAc_c mdCcAc_c;
    daPly_c *mPlayer;
    Vector3 mSpawnPos;
    Vector3 mMuzzlePos;
    s32 mTimer;
    s16 mTargetPitch;
    s16 mTargetAngleY;
    s16 mHomeAngleY;
    u8 pad_17e[0x2];
    s32 mState;
    u8 mVariant;
    u8 mLoadStep;
    u8 pad_186[0x2];
    s32 mRecoil;
    s32 mRecoilSpeed;
    u8 pad_190[0x4];
    s32 mBarrelRestY;

    virtual ~daCnn_c() {}

    virtual int InitResources();
    virtual int CleanupResources();
    virtual int Behavior();
    virtual int Render();

    void UpdateModel();
    void StateLoad();
    void StateWaitForRider();
    void StateFire();
    void StateAim();
    void PickNextAim();
};

typedef char daCnn_c_size_must_be_0x198[sizeof(daCnn_c) == 0x198 ? 1 : -1];

#endif
