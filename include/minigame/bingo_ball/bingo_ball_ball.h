#ifndef CMGSMARTBALL_BALL_C_H
#define CMGSMARTBALL_BALL_C_H
#include "base_types.h"
#include "minigame/bingo_ball/bingo_ball_object.h"

struct cMgSmartball_ball_c : cMgSmartball_object_c {
    virtual void SaveSnapshot();
    virtual void Update();
    virtual void RestoreInitial();
    cMgSmartball_ball_c(dScMgSmartball_c *manager, int index, Vector2 pos);
    ~cMgSmartball_ball_c() {}

    void PlayHitSound(int a1, Vector2 *vel);
    void Freeze();
    int HasHit();
    int  IsOut();
    int  ArmExpire(int val);
    int  IsFinished();
    void Burst();
    void PutInPlay();
    int HitWing(Vector2 *src);
    int HitSwitches(Vector2 *arg);
    int HitPakkuns(Vector2 *arg);
    int HitDokans(Vector2 *arg);
    int HitPropellers(Vector2 *pos);
    int HitKinokos(Vector2 *pos);
    int CheckExits(Vector2 *pos);
    int AtSpring(Vector2 *pos);
    int OnSlope(Vector2 *pos);
    int NeedsRespawn(Vector2 *pos);
    void QueueBehind();
    void UpdatePhysics();
    void DrawMarker();

    s32 mZoneCooldown;   

    u8  mUpperWallSolid; 

    u8  mUnusedWallFlag;      
    u8 state3a;       

    u8 state3b;
    s32 mZoneDwell;      

    s32 mExpireTimer;    

    s32 mSwallowX;
    s32 mSwallowZ;

    u8  hit[0x20];
    u8  hitA[0x20];
    u8  hitB[0x20];
    u8  hitC[0x20];
    u8  anyHit;
    u8  specialHit;
    u8  nearby[0x19];

    u8  pad_0e7[0x11]; 

    s32 targetIndex;
    s32 mCollisionCooldown; 

    u8  mIsWaiting;      

    u8  pad_101[0x3];
    s32 mQueueGap;       

    s32 mFrozenPos0;     

    s32 mFrozenPos1;
    u8  mIsFrozen;       

    u8  pad_111[0x3];
    Vector2 mLastPos; 

    s32 mStuckFrames;    

    u8  mPipeUsed;       

    u8  mInPlay;         

    u8  pad_122[0x2];
    s32 soundTimer;   
    u8  soundPlayed;
    u8  mExitGateOpen;   

    u8  pad_12a[0x2];
};

typedef char cMgSmartball_ball_c_size_must_be_0x12c[sizeof(cMgSmartball_ball_c) == 0x12c ? 1 : -1];

#endif
