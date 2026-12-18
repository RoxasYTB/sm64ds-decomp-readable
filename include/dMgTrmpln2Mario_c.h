#ifndef DMGTRMPLN2MARIO_C_H
#define DMGTRMPLN2MARIO_C_H

#include "types.h"
#include "dExtAnmModel_c.h"
#include "dMgTrmpObjAdapter_c.h"

/* dMgTrmpln2Mario_c, the Mario of Trampoline2. */
struct dMgTrmpln2Mario_c : dMgTrmpRingObjAdapter_c {
    dMgTrmpln2Mario_c();
    ~dMgTrmpln2Mario_c();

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

    Vector3 mPos;           /* 0x24 */
    Vector3 mPrevPos;       /* 0x30 -- mPos before this frame's move */
    Vector3 mVel;           /* 0x3c */
    s32 mGravityStep;       /* 0x48 -- ApproachLinear step of mVel.y toward the fall speed */
    s32 mBounceVy;          /* 0x4c -- mVel.y as the bounce left it */
    u8 pad_50[0x2];         /* 0x50 */
    s16 mRotY;              /* 0x52 -- leans toward mVel.x, +/-0x2000 */
    u8 pad_54[0x2];         /* 0x54 */
    s16 mScreenPos[2];      /* 0x56 -- Camera_ProjectToScreen16 output */
    u8 pad_5a[0x2];         /* 0x5a */
    s32 mParticleId;        /* 0x5c -- Particle::System unique ID */
    s32 mAnim;              /* 0x60 -- anim number; also the bank-1 voice */
    s32 mWallBumpTimer;     /* 0x64 -- counts to 5 before the next wall bump reacts */
    s32 pad_68;             /* 0x68 -- only ever stored 0 */
    s16 mTimer;             /* 0x6c -- state countdown */
    s16 mVisible;           /* 0x6e -- Render draws only while set */
    void (dMgTrmpln2Mario_c::*mState)(); /* 0x70 -- the current state's {code, 0} record */
    dExtAnmModel_c mAnmModel; /* 0x78 -- 0x64 bytes: UpdateMatrix sets its mat4x3, the
                             * states drive its dExtFrameCtrl_c base and read its file */
};

typedef char dMgTrmpln2Mario_c_size_must_be_0xdc[sizeof(dMgTrmpln2Mario_c) == 0xdc ? 1 : -1];

#endif
