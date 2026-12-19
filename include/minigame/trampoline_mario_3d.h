#ifndef DMGTRMPLN3DMARIO_C_H
#define DMGTRMPLN3DMARIO_C_H

#include "base_types.h"
#include "engine/model/model_animated.h"
#include "minigame/trampoline_object_adapter.h"

struct dMgTrmpln3DMario_c : dMgTrmpObjAdapter_c {
    dMgTrmpln3DMario_c();
    ~dMgTrmpln3DMario_c();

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
    void StateGoal();
    void EnterGoal();
    void StateLand();
    void EnterLand();
    void StateFallToLedge();
    void EnterFallToLedge();
    void StateHardBounce();
    void BounceOffLineA();
    void StateBounce();
    void BounceOffLineB();
    void JumpOff();
    void StateMissed();
    void EnterMissed();
    void StateFall();
    void EnterFall();
    void StateWalkBack();
    void EnterWalkBack();
    void StateOnLedge();
    void EnterOnLedge();
    void StateWalkIn();
    void Trmp3DMario_EnterWalkIn();
    void StateOnGround();
    void EnterOnGround();
    void StateOffstage();
    void EnterOffstage();
    int Load();

    Vector3 mPos;
    Vector3 mPrevPos;
    Vector3 mVel;
    s32 mGravityStep;
    s32 mBounceVy;
    u8 pad_48[0x2];
    s16 mRotY;
    u8 pad_4c[0x2];
    s16 mScreenPos[2];
    s16 mHeightRow;
    s32 mParticleId;
    s32 mAnim;
    s32 pad_5c;
    s16 mTimer;
    u8 pad_62[0x2];
    void (dMgTrmpln3DMario_c::*mState)();
    dExtAnmModel_c mAnmModel; 
};

typedef char dMgTrmpln3DMario_c_size_must_be_0xd0[sizeof(dMgTrmpln3DMario_c) == 0xd0 ? 1 : -1];

#endif
