#ifndef DARNK_C_H
#define DARNK_C_H

#include "types.h"

#include "dEnemyBase_c.h"
#include "dExtAnmModel_c.h"
#include "dCcAc_c.h"
#include "PathPtr.h"
#include "dExtShadowModel_c.h"
#include "dBgCh_Actr.h"

struct daPly_c;

struct daRNk_c : dEnemyBase_c {
    dCcAc_c         mdCcAc_c;
    dBgCh_Actr      mWithMeshClsn;
    dExtAnmModel_c mAnmModel;
    dExtShadowModel_c     mShadowModel;
    s32             mState;

    u8              mStep;
    u8  pad_391[0x3];

    s32             mFlagID;
    daPly_c *mPlayer;

    Vector3         mSpawnPos;

    s16             mTargetAngleY;
    s16             mUnusedAngle;

    u8              mHasPlayerUsedCannon;

    u8              mPathPtToJumpAt1;
    u8              mPathPtToJumpAt2;

    u8              mPlayerWon;

    s8              mTrackedStar;
    u8              mStarID;

    u8              mFootstepDone;

    u8              mRestartTalk;
    u8              mHasFinished;
    u8              mIsRacing;
    u8              mIsTalkingToMario;
    u8  pad_3b7[0x1];
    s32             mNumPathPts;

    s32             mCurPathPt;

    Vector3         mPrevPathPt;
    Vector3         mPathTarget;
    PathPtr         mPathPtr;

    virtual ~daRNk_c() {}

    int Behavior();
    int CleanupResources();
    int InitResources();
    int Render();

    void PlayFootsteps();
    void BeginJump();
    int DetectBowlingBall();
    int FollowPath();
    void StateAfterRace();
    void StateStop();
    void StateDecelerate();
    void StateRace();
    void StateShowInitText();
    void StateWaitBeforeRace();
    void UpdateModelAndShadow();

    enum State {
        STATE_WAIT_FOR_PLAYER = 0,
        STATE_OFFER_RACE = 1,
        STATE_RACE = 2,
        STATE_PULL_UP = 3,
        STATE_STOP = 4,
        STATE_POST_RACE_TALK = 5
    };
};

typedef char daRNk_c_size_must_be_0x3e0[sizeof(daRNk_c) == 0x3e0 ? 1 : -1];

#endif
