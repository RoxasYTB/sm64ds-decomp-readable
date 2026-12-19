#ifndef DACOIN_C_H
#define DACOIN_C_H

#include "types.h"
#include "dActor_c.h"
#include "dExtCommonModel_c.h"
#include "dExtShadowModel_c.h"
#include "dCcAc_c.h"
#include "dBgCh_Actr.h"
#include "math/Matrix.h"

struct daStarBase_c;

struct daCoin_c : dActor_c {
    s32 mPuzzleManagerID;

    dExtCommonModel_c mCommonModel1;

    dExtCommonModel_c mCommonModel2;

    dExtShadowModel_c mShadowModel;

    dCcAc_c mdCc_c;

    dBgCh_Actr mWithMeshClsn;
    Matrix4x3 mShadowMat;
    s32 mFloorPosY;

    dActor_c *mFollowTarget;
    s32 mCoinType;
    s32 mBehaviorType;
    u16 mDisappearTimer;
    u8  mNoClsnTimer;

    u8  mSpawnFilter;
    s8  mTrackStarID;
    u8  pad_3ad[0x1];

    u8  mCoinFlags;

    u8  mBlockScanned;
    u8  mInBrickBlock;

    virtual ~daCoin_c();

    virtual s32  InitResources();
    virtual s32  CleanupResources();
    virtual s32  Behavior();
    virtual s32  Render();
    virtual s32  OnYoshiTryEat();
    virtual void OnTurnIntoEgg(daPly_c &player);

    void LinkToBlock();
    int KillIfCollected();
    void ProbeFloor();
    int CheckInYoshiMouth();
    daStarBase_c *FindStarMarker();
    void BounceOffWall();
    void Step();
    void UpdateModelMatrix();
    void CollectBlueCoin(daPly_c *player);
    void CollectRedCoin(daPly_c *player);
    void CollectYellowCoin(daPly_c *player);
    int CheckPlayerHit();
    void StateFollowTarget();
    void StateLaunchNearPlayer();
    void StateSlideAwayFromMario();
    void StateBounce();
    void StateRest();
    void StateIdle();
    void StateDrop();
};

typedef char daCoin_c_size_must_be_0x3b4[sizeof(daCoin_c) == 0x3b4 ? 1 : -1];

#endif
