#ifndef DSCMGSNOWBALL_C_H
#define DSCMGSNOWBALL_C_H
#include "minigame/single_screen_3d_base.h"
#include "engine/model/model_simple.h"
#include "engine/math/vector_2d.h"

#define SNOWBALL_NUM_LANES      0x10
#define SNOWBALL_MAX_ROWS       0x2e0
#define SNOWBALL_NUM_PROBES     0x20
#define SNOWBALL_NUM_BREAKABLES 0x80
#define SNOWBALL_NUM_PROPS      0x80
#define SNOWBALL_NUM_SPRAYS     0x20

struct SnowSpray {
    SnowSpray() {}
    ~SnowSpray() {}

    Vector3 pos; 

    Vector3 vel;
    s32 life;
    s32 sprite;
    u8 active;
    u8 pad21[3];
};

typedef char SnowSpray_size_must_be_0x24[sizeof(SnowSpray) == 0x24 ? 1 : -1];

struct dScMgSnowball_bit {
    s32 x;
    s32 y;          
    s32 vx;         
    s32 vy;         
    s32 fallSpeed;
    u16 holdTimer;  
    u16 driftTimer; 
    u16 fallTimer;  
    u8 active;      
    u8 kind;
    u8 driftState;  
    u8 fallState;   
    u8 visible;
    u8 spriteA;
    u8 spriteB;     
    u8 pad21[3];
};

typedef char dScMgSnowball_bit_size_must_be_0x24[sizeof(dScMgSnowball_bit) == 0x24 ? 1 : -1];

struct dScMgSnowball_c : dScMgSingle3DBase_c {
    dScMgSnowball_c();
    virtual ~dScMgSnowball_c();

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void StartRound(int arg);
    virtual int  OnGraphCallback0();
    virtual int  OnGraphCallback2();
    virtual int  OnGraphCallback3();

    void SnowSpray_DrawAll();
    void SnowSpray_UpdateAll();
    void SnowSpray_ClearAll();
    int  IsInWater(int *point);
    int  HitsBreakable(int *point);
    int  HitsWall(int *point);
    void UpdateSnowball();
    void UpdateCamera();
    void RedrawCourse();
    void DrawCourseColumn(int col, int flag);
    void BuildCourse();
    void ResetScene();

    void Bit_DrawAll();
    void Bit_StateFallSlowDown(int idx);
    void Bit_StateFallSpeedUp(int idx);
    void Bit_StateFallStart(int i);
    void BitA_StateDriftStop(int idx);
    void BitA_StateDriftLeft(int i);
    void BitA_StateDriftRight(int index);
    void BitA_StatePause(int i);
    void Bit_RunKindA(int i);
    void BitB_StateDriftStop(int i);
    void BitB_StateDriftLeft(int idx);
    void BitB_StateDriftRight(int index);
    void BitB_StatePause(int idx);
    void Bit_RunKindB(int idx);
    void Bit_PickKind(int idx);
    void Bit_UpdateAll();
    void Bit_InitAll();

    u16 mTileMap[SNOWBALL_NUM_LANES][SNOWBALL_MAX_ROWS];
    Vector2 mPos;
    Vector2 mPrevPos;
    Vector2 mDrawPos;
    Vector2 mSoundPos;         
    s32 mUphillDebt;        

    s32 mGoalCenterX;       

    Vector2 mVel;
    Vector2 mScroll;        

    Vector2 mTouch;
    s16 mRollAngle;
    s16 mAngleY;            

    s16 mHeadingAngle;
    s16 mPrevRollAngle;
    s16 mPrevAngleY;
    s16 mPrevHeadingAngle;
    Vector3 mSpinAxis;
    s32   mSpinQuat[4];
    s32 mBallSize;          

    dExtSimpleModel_c mModel;
    BMD_File *mBallBmd;     
    u8    mProbeHit[SNOWBALL_NUM_PROBES];
    u8    mProbePush[SNOWBALL_NUM_PROBES];
    u8    mProbeWater[SNOWBALL_NUM_PROBES];
    u8    mArray1Active[SNOWBALL_NUM_BREAKABLES];
    Vector2 mArray1[SNOWBALL_NUM_BREAKABLES];
    s32   mArray1Kind[SNOWBALL_NUM_BREAKABLES]; 
    u8    mArray1Hit[SNOWBALL_NUM_BREAKABLES]; 
    u8    mArray2Active[SNOWBALL_NUM_PROPS];
    s32   mArray2Kind[SNOWBALL_NUM_PROPS]; 
    Vector2 mArray2[SNOWBALL_NUM_PROPS];
    s32   mAnimCounter;     
    s32   mTimeLeft;        
    s32   mScore;           
    u8    mHitBreakable;
    u8    mAllWater;
    u8    mSoundPending;
    u8    pad_b9e7[0x1];
    Vector2 mHitSound;      
    s32 mMeltStarted;       

    s32   mState;           
    u8 mScreensSwapped;     
    u8    pad_b9f9[0x3];
    s32   mCountdownTimer;  
    s32 mStartY;
    s32   mGoalY;           
    s32 mScrollLimit;
    s32   mCrashTimer;
    s32   mEndDelayTimer;
    SnowSpray mSprays[SNOWBALL_NUM_SPRAYS];
    static const int BIT_NUM = 50;
    dScMgSnowball_bit mBits[BIT_NUM];
};

typedef char dScMgSnowball_c_size_must_be_0xc59c[sizeof(dScMgSnowball_c) == 0xc59c ? 1 : -1];

#endif
