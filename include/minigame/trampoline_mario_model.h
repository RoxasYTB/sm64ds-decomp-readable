#ifndef DMGTRMPLN2MARIO_C_H
#define DMGTRMPLN2MARIO_C_H

#include "base_types.h"
#include "engine/model/model_animated.h"
#include "minigame/trampoline_object_adapter.h"

struct dMgTrmpln2Mario_c : dMgTrmpRingObjAdapter_c {
    dMgTrmpln2Mario_c();
    ~dMgTrmpln2Mario_c();

    virtual Vector3 *GetPos();
    virtual Vector3 *GetPrevPos();
    virtual Vector3 *GetVelocity();
    virtual int IsActive();

    void Render();
    void UpdateMatrix();
    void Update();
    void ApplyGravity();
    void StateKnockedOut();
    void EnterByKind();
    void StateBounce();
    void BounceOffLineA();
    void StateWallBounce();
    void BounceOffLineB();
    void EnterBounce();
    void StateRespawnWait();
    void EnterRespawnWait();
    void StateMissed();
    void EnterMissed();
    void StateFall();
    void EnterFall();
    void StateAppearWait();
    void EnterAppearWait(short timer);
    void StateHidden();
    void EnterHidden();
    int Load();

    Vector3 mPos;
    Vector3 mPrevPos;
    Vector3 mVel;
    s32 mGravityStep;
    s32 mBounceVy;
    u8 pad_50[0x2];
    s16 mRotY;
    u8 pad_54[0x2];
    s16 mScreenPos[2];
    u8 pad_5a[0x2];
    s32 mParticleId;
    s32 mAnim;
    s32 mWallBumpTimer;
    s32 pad_68;
    s16 mTimer;
    s16 mVisible;
    void (dMgTrmpln2Mario_c::*mState)();
    dExtAnmModel_c mAnmModel; 
};

typedef char dMgTrmpln2Mario_c_size_must_be_0xdc[sizeof(dMgTrmpln2Mario_c) == 0xdc ? 1 : -1];

#endif
