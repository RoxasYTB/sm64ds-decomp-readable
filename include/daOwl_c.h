#ifndef DAOWL_C_H
#define DAOWL_C_H

#include "types.h"

#include "dEnemyBase_c.h"
#include "dExtAnmModel_c.h"
#include "dCcAcPos_c.h"
#include "dExtShadowModel_c.h"
#include "dBgCh_Actr.h"

struct daOwl_c : dEnemyBase_c {
    struct State {
        int (daOwl_c::*mEnter)();
        int (daOwl_c::*mMain)();
    };

    dCcAcPos_c mdCcAcPos_c;
    dBgCh_Actr mWithMeshClsn;
    dExtAnmModel_c mAnmModel;
    dExtShadowModel_c mShadowModel;
    Matrix4x3 mShadowMat;
    State *mCurrentState;
    struct daPly_c *mRider;
    struct daPly_c *mTalkTarget;
    u8  mTalkState;
    u8  pad_3d5[3];
    Vector3 mAnchor;
    u8  mOpacity;
    u8  pad_3e5[3];
    s32 mOwlScratch;
    s16 mWanderAngleY;
    u8  pad_3ee[2];
    fx32 mAnimSpeed;
    u32 mSoundHandle;

    virtual ~daOwl_c();

    int Behavior();
    int CleanupResources();
    int InitResources();
    void OnPendingDestroy();
    int Render();

    void TryPickUpRider();
    int UpdateReturn();
    int EnterReturn();
    int UpdateCarrying();
    int EnterCarrying();
    int UpdateHover();
    int EnterHover();
    int UpdateTalk();
    int EnterTalk();
    int UpdateDormant();
    int EnterDormant();
    int ChangeState(State *state);
    void UpdateModelTransform();
    void FollowRiderMatrix();
};

typedef char daOwl_c_size_must_be_0x3f8[sizeof(daOwl_c) == 0x3f8 ? 1 : -1];

#endif
