#ifndef DSCMGROULETTE_C_H
#define DSCMGROULETTE_C_H
#include "minigame/single_screen_3d_base.h"
#include "engine/model/model_file.h"
#include "minigame/card_dealer.h"
#include "engine/model/model_simple.h"
#include "engine/math/vector_2d.h"

struct RouletteRacer {
    RouletteRacer();
    ~RouletteRacer();

    Vector2 pos;
    s32 grabX;
    s32 grabY;
    Vector2 step;
    Vector2 target;
    Vector2 home;
    s32 priority; 
    s16 tile;
    s16 payout;
    s16 hop;
    u8 state;
    u8 pad33;
};

typedef char RouletteRacer_size_must_be_0x34[sizeof(RouletteRacer) == 0x34 ? 1 : -1];

struct RouletteBoard;
typedef void (RouletteBoard::*RouletteBoardState)();

struct RouletteBoard {
    RouletteBoardState mState;
    BMD_File *mWheelFile;
    BMD_File *mBallFile;
    dExtSimpleModel_c mWheel;
    dExtSimpleModel_c mBall;
    s32 mBallRadius;
    s32 mBallRadiusVel;
    s32 mSpinSpeed;            
    s32 mRollSoundHandle;
    s16 mOrbitAngle;
    s16 mBoardAngle;
    s16 mSlowBias;
    s16 mAngleStep;
    s16 mBoardSpin;
    s16 mStopTile;             
    s16 mRollSound;            

    s16 pad_ce;
    s32 mBraking;

    void StateSpin();
    void StateSlow();
};

typedef char RouletteBoard_size_must_be_0xd4[sizeof(RouletteBoard) == 0xd4 ? 1 : -1];

struct dScMgRoulette_c : dScMgSingle3DBase_c {
    virtual ~dScMgRoulette_c() {}

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void StartRound(int arg);
    virtual int  CanEndState(int mode);

    Dealer mDealer;
    RouletteRacer mRacers[5];
    u8 mMeter[4][0x18];
    RouletteBoard mBoard;
    s32   mUnusedScale;
    s16 mCameraPreset;     

    s16   mPhase;            

    s16   mPhaseTimer;       
    s16   mUnusedTimer;
    u8    mUnusedByteA;
    u8    mUnusedByteB;
    u8    mUnusedByteC;
    u8    mUnusedByteD;
    u8    mUnusedByteE;
    u8    pad_53f1[0x1];
    s16   mScore;            
    s16   mUnusedPayout;
    s16   mTargetScore;      
    s32   mDealIndex;        
    s32   mRacerCount;       
};

void Roulette_DrawResultsThunk(dScMgRoulette_c *);

typedef char dScMgRoulette_c_size_must_be_0x5400[sizeof(dScMgRoulette_c) == 0x5400 ? 1 : -1];

#endif
