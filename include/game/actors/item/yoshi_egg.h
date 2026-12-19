#ifndef DAYEGG_C_H
#define DAYEGG_C_H

#include "base_types.h"
#include "game/actor/enemy.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"

enum daYegg_State {
    daYegg_STATE_FOLLOW_PLAYER = 0,
    daYegg_STATE_SEEK          = 1,
    daYegg_STATE_WOBBLE        = 2,
    daYegg_STATE_DROP          = 3
};

enum daYegg_Flag {
    daYegg_FLAG_ATTACHED = 0x100,
    daYegg_FLAG_FLYING = 0x400,
    daYegg_FLAG_DROPPED = 0x2000
};

struct daYegg_c : dEnemyBase_c {
    dCcAc_c             mdCcAc_c;
    dBgCh_Actr          mWithMeshClsn;
    dExtAnmModel_c mAnmModel;
    dExtShadowModel_c         mShadowModel;

    daPly_c *mPlayer;

    Matrix4x3 mShadowMtx;

    Vector3 mSpawnPos;

    Vector3 mLastPos;

    Vector3 mHoldTarget;

    s16 mGoalAngleX;
    s16 mGoalAngleY;
    s16 mGoalAngleZ;
    s16 mEasedAngleX;
    s16 mEasedAngleY;
    s16 mEasedAngleZ;

    s32 mState;

    s32 mHoldOffsetZ;
    u8  pad_3f8[0x4];

    s32 mTargetedIds[5];
    u32 mTargetId;                              
    s32 mParticleHandle;                        
    s32 mSoundHandle;                           
    u8  mTargetedCount;
    u8  mWobbling;                              

    u8 mHoldFreezeTimer;

    u8  mStallTimer;

    u8  mPayoutIdx;
    u8  mPayoutDone[5];
    u8  mBurstDone;                             

    s8 mStarSlot;                               

    u8  mParamHigh;
    u8  pad_429[0x3];

    virtual ~daYegg_c();

    int HasStarPayout();
    int HasBlueCoinPayout();
    unsigned char GetCoinPayoutCount();
    int IsEvenParamVariant();
    void HandleWallHit(int arg);
    void PayOut();
    void SpawnBlueCoins(const Vector3 *b, int count, int sl, short heading);
    void ExecuteDrop();
    void EnterDrop();
    void ExecuteWobble();
    void EnterWobble();
    void SeekStraight();
    void SeekHoming();
    void ExecuteSeek();
    void EnterSeek();
    void ExecuteFollowPlayer();
    void EnterFollowPlayer();
    void RunState();
    void ChangeYeggState(int i);
    void BurstAndPayOut();
    int IsStalled();
    void UpdateTilt();
    void UpdateShadow();
    void UpdateModelMatrix();
    int FindTarget(int a1, int best);
    int HandleCylinderHit();
    int Behavior();
    int CleanupResources();
    int InitResources();
    int Render();
};

typedef char daYegg_c_size_must_be_0x42c[sizeof(daYegg_c) == 0x42c ? 1 : -1];

#endif
