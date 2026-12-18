#ifndef DMGTRMPLN3DMARIO_C_H
#define DMGTRMPLN3DMARIO_C_H

#include "types.h"
#include "dExtAnmModel_c.h"
#include "dMgTrmpObjAdapter_c.h"

/* dMgTrmpln3DMario_c, the Mario of Trampoline. */
struct dMgTrmpln3DMario_c : dMgTrmpObjAdapter_c {
    dMgTrmpln3DMario_c();
    ~dMgTrmpln3DMario_c();

    virtual Vector3 *GetPos();
    virtual Vector3 *GetPrevPos();
    virtual Vector3 *GetVelocity();
    virtual int IsActive();

    /* out of line, in ROM order */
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

    Vector3 mPos;           /* 0x1c */
    Vector3 mPrevPos;       /* 0x28 -- mPos before this frame's move */
    Vector3 mVel;           /* 0x34 */
    s32 mGravityStep;       /* 0x40 -- ApproachLinear step of mVel.y toward the fall speed */
    s32 mBounceVy;          /* 0x44 -- mVel.y as the bounce left it */
    u8 pad_48[0x2];         /* 0x48 */
    s16 mRotY;              /* 0x4a */
    u8 pad_4c[0x2];         /* 0x4c */
    s16 mScreenPos[2];      /* 0x4e -- Camera_ProjectToScreen16 output */
    s16 mHeightRow;         /* 0x52 -- row of the height table sTrmpRowHeights */
    s32 mParticleId;        /* 0x54 -- Particle::System unique ID */
    s32 mAnim;              /* 0x58 -- anim number; also the bank-1 voice */
    s32 pad_5c;             /* 0x5c -- only ever stored 0 */
    s16 mTimer;             /* 0x60 -- state countdown */
    u8 pad_62[0x2];         /* 0x62 */
    void (dMgTrmpln3DMario_c::*mState)(); /* 0x64 -- the current state's member-pointer record */
    dExtAnmModel_c mAnmModel; /* 0x6c -- 0x64 bytes: UpdateMatrix sets its mat4x3, the
                             * states drive its dExtFrameCtrl_c base and read its file */
};

typedef char dMgTrmpln3DMario_c_size_must_be_0xd0[sizeof(dMgTrmpln3DMario_c) == 0xd0 ? 1 : -1];

#endif
