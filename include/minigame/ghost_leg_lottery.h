#ifndef DSCMGAMIDA_C_H
#define DSCMGAMIDA_C_H
#include "minigame/minigame_scene_base.h"
#include "engine/math/vector_2d.h"

struct dScMgAmida_c_Piece {
    dScMgAmida_c_Piece() {}
    ~dScMgAmida_c_Piece() {}

    Vector2 pos;
    Vector2 vel;
    s32 timer;
    u8  active;
};
typedef char dScMgAmida_c_Piece_size_must_be_0x18[sizeof(dScMgAmida_c_Piece) == 0x18 ? 1 : -1];

struct dScMgAmida_c : dScMgBase_c {
    struct Point {
        s32 x;
        s32 y;
        Point() {}
        Point(const Point &o) : x(o.x), y(o.y) {}
        ~Point() {}
    };

    virtual ~dScMgAmida_c();
    virtual s32  InitResources();
    virtual void AfterCleanupResources(u32 vfSuccess);
    virtual s32  Behavior();
    virtual s32  Render();

    virtual void StartRound(int arg);
    virtual void InitSubScreenBg();
    virtual void PaintSquare(int cx, int cy, int colour, int size);
    virtual int  IsAltVariant();
    virtual int IsVariant2();

    void ShuffleGoals(int count);
    void ClearStroke();
    void CheckHurryButton();
    void CheckEdgeBoost();
    void HandlePen();
    int  ProbeRung(Point p1, Point p2);
    int  StepWalker(int walker, int dir);
    void StepWalkers();
    void InitWalkers();
    void SetupRound();
    void RenderBoard();
    void RenderBoardAlt();

    Vector2 mWalkerCell[4];
    s8  mWalkerMark[4];
    s32 mWalkerDir[4];
    s32 mLanePerm[4];
    s32 mLaneWants[4];
    s8  mWalkerDone[4];
    s32 mWalkerDelay[4];
    s32 mWalkerCount;
    s32 mWalkersDone;
    s32 mState;               
    u8  mFinished;            
    u8  mRoundFailed;         
    u8  pad_46d6[0x2];

    Point mLineStart;
    Point mLineEnd;
    Point mPenStart;
    Point mPen;
    Point mPrev;
    s32 mLineEndY;            
    u8  mLineStartSet;
    u8  mLineEndSet;
    u8  mLineCommit;
    u8  mSetupInk;            

    u8  mProbeMode;
    u8  mProbeHit;
    u8  mLineCount;
    u8  pad_470b;
    u8 *mStrokeGrid;          

    u8 *mInkGrid;             
    s32 mLaneResult[4];       
    Vector2 mLanePos[4];      
    Vector2 mLaneVel[4];      
    s32 mFinaleTimer;
    dScMgAmida_c_Piece mPieces[0x80];
    s32 mScrollSpeed;          
    s32 mScrollAccum;          
    s32 mUnusedRoundFlag;
    s32 mRoundCount;           
    s32 mLaneFlashTimer[4];   
    s32 mLaneFlashFrame[4];
    u8  mLaneFlashFlag[4];    
    s32 mLaneAnimTimer[4];    
    s32 mLaneAnimFrame[4];    
    u16 mBgScrollPhase;        
    u8  pad_53be[0x2];
    s32 mResultWaitTimer;
    s32 mStartBannerTimer;      
    u8  mPenTapped;
    u8  pad_53c9[0x3];
    s32 mPenSoundHandle;
    s32 mEndDelayTimer;         
    s32 mPatternIndex;          
    s32 mEdgeBoostCount;       
    u8  mEdgeBoost;            
    u8  mHurry;                
    u8  mPenLocked;
    u8  pad_53df;
    s32 mRoundTimer;             
    s32 mLineColor;
    s32 mScore;                  
    u8  pad_53ec[0x10];
};

typedef char dScMgAmida_c_Point_size_must_be_0x8[sizeof(dScMgAmida_c::Point) == 0x8 ? 1 : -1];
typedef char dScMgAmida_c_size_must_be_0x53fc[sizeof(dScMgAmida_c) == 0x53fc ? 1 : -1];

#endif
