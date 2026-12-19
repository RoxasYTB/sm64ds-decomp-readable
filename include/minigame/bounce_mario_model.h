#ifndef DMGJUMP3DMARIO_C_H
#define DMGJUMP3DMARIO_C_H

#include "engine/model/model_animated.h"
#include "nitro/fx/fx_types.h"

struct dMgJump3DMario_c;
typedef void (dMgJump3DMario_c::*Jump3DState)();

struct dMg3DHeyhoObjAdapter_c {
    dMg3DHeyhoObjAdapter_c();
    ~dMg3DHeyhoObjAdapter_c() {}

    virtual void *GetPos() = 0;
    virtual void *GetVelocity() = 0;
    virtual int IsLaunched() = 0;

    Vector3 mAnchor;
    u16 mCommand;
    u8 pad_012[2];
    Vector3 mPos;
    Vector3 mVel;
    u8 pad_02c[2];
    s16 mAngleY;
    u8 pad_030[2];
    s16 mTimer;
    u8 pad_034;
    u8 mVisible;
    s16 mScreenX;
    s16 mScreenY;
    u8 pad_03a[2];
    Jump3DState mState;
    int mAnimIdx;
    u8 pad_048[4];
};

struct dMgJump3DMario_c : dMg3DHeyhoObjAdapter_c {
    dMgJump3DMario_c();
    ~dMgJump3DMario_c();

    virtual void *GetPos();
    virtual void *GetVelocity();
    virtual int IsLaunched();

    void UpdateModelMatrix();
    void Draw();
    void Update();
    void StateDamp();
    void EnterDamp();
    void StateHold();
    void EnterHold();
    void StateMove();
    void EnterMove();
    void StateFallOut();
    void StartFallOut();
    void StateRiseOut();
    void StartRiseOut();
    void EnterHit();
    void StateBounce();
    void EnterBounce();
    void StateWindUp();
    void StartWindUp(int timer);
    void StateIdle();
    void HideAndIdle();
    void StateRespawn();
    void EnterRespawn();
    int LoadResources();

    dExtAnmModel_c mAnmModel;
    u8 pad_0b0[0x08];
};

typedef char dMg3DHeyhoObjAdapter_c_size_must_be_0x4c[
    sizeof(dMg3DHeyhoObjAdapter_c) == 0x4c ? 1 : -1];
typedef char dMgJump3DMario_c_size_must_be_0xb8[
    sizeof(dMgJump3DMario_c) == 0xb8 ? 1 : -1];

#endif
