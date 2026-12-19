#ifndef DSCMGPANEL_C_H
#define DSCMGPANEL_C_H
#include "minigame/minigame_scene_base.h"

struct dScMgPanel_Banner {
    s32 x;
    s32 y;
    u16 timer;
    u16 hold;
    u8 active;
    u8 visible;
    u8 state;
    u8 pad_0f;
};

struct dScMgPanel_Shake {
    s32 unusedWord;
    s32 offset;
    u16 timer;
    u8 active;
    u8 state;
};

struct dScMgPanel_Scroll {
    s32 x;
    s32 y;
    s32 z;
    s32 vel;
    u8 on;
    u8 phase;
    u8 timer;

    u8 spawnDelay;
};

struct dScMgPanel_Particle {
    s32 x;
    s32 y;
    s32 vx;
    s32 vy;
    u8 active;
    u8 stuck;
    u8 kind;
    u8 frame;
    u8 tick;
    u8 visible;
    u8 drift;
    u8 pad_17;
};

typedef char dScMgPanel_Banner_size_must_be_0x10[sizeof(dScMgPanel_Banner) == 0x10 ? 1 : -1];
typedef char dScMgPanel_Shake_size_must_be_0xc[sizeof(dScMgPanel_Shake) == 0xc ? 1 : -1];
typedef char dScMgPanel_Scroll_size_must_be_0x14[sizeof(dScMgPanel_Scroll) == 0x14 ? 1 : -1];
typedef char dScMgPanel_Particle_size_must_be_0x18[sizeof(dScMgPanel_Particle) == 0x18 ? 1 : -1];

struct dScMgPanel_c : dScMgBase_c {
    virtual ~dScMgPanel_c();
    virtual s32 InitResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void StartRound(int arg);

    s32 mSlide;
    s32 mSlideY;
    s32 mSlideVel;
    s32 mUnusedSlideWord;
    u16 mHold;
    u8 pad_4672[0x2];
    u8 mSlideOn;
    u8 mSlideStep;
    u8 mSlideFlag;
    u8 mSlideLeft;
    dScMgPanel_Banner mBanner;
    dScMgPanel_Shake mShake[1];
    dScMgPanel_Scroll mScroll;
    dScMgPanel_Particle mParticles[0x40];
    s32 mState;
    s32 mIntro;
    s32 mDealt;
    s32 mFaceSet;
    s32 mCount;
    s32 mWidth;
    s32 mFlips;
    s32 mX[0x24];
    s32 mY[0x24];

    s32 mLastPuzzle;

    u16 mFlipFrame[0x24];
    u16 mAnimTimer[0x24];
    u16 mFlipDelay[0x24];
    u16 mResultTimer;     

    s16 mUnusedDelay;
    u16 mDelay;
    u16 mScrollFrames;     

    u8 mPastFlips[5][0xa]; 

    u8 mKind[0x24];
    u8 mFace[0x24];
    u8 mGoal[0x24];    
    u8 mVisible[0x24]; 
    u8 mFastFlip[0x24]; 

    u8 mFlipAt[0x20];   
    u8 mTouchLog[0x10]; 

    u8 mFlipCount;
    u8 mClear;
    u8 mInputState;
    u8 mMovesUsed;
    u8 mCredits;
    u8 mCreditsOn;    
    u8 mTouchCount;
    u8 mReplayStep;
    u8 mSolved;       

    u8 mGoalTimer;
    u8 mGoalFrame;    
    u8 mBusy;
    u8 mUnusedFlag;
    u8 mCheckDelay;   

    void Particle_DrawAll();
    void Particle_UpdateAll();
    void Particle_Spawn(int x, int y, int mode);
    void Particle_ClearAll();
    void Scroll_Update();
    void Scroll_Start();
    void Scroll_Stop();
    void EnableOverlayLayer();
    void Shake_StateLoseTry(int index);
    void Shake_StateShake(int index);
    void Shake_StateIdle(int index);
    void Shake_Update();
    void Shake_Start();
    void Shake_Stop();
    void Banner_Draw();
    void Banner_StateIdle();
    void Banner_StateSettle();
    void Banner_StatePopUp();
    void Banner_Update();
    void Banner_Show(int i);
    void DrawCursor();
    void DrawHud();
    void ReloadSlideDelay();
    void TickSlideDelay();
    void ClearSlideFlag();
    void SetSlideFlag();
    void IntroCard_StateDone();
    void IntroCard_StateSlideOut();
    void IntroCard_StateHold();
    void IntroCard_StateSlideIn();
    void IntroCard_StateStart();
    void IntroCard_Update();
    void IntroCard_Start();
    void StartSolveCheck();
    void Answer_StateFlipSolution();
    void Answer_StateFindSolution();
    void Answer_StateResetBoard();
    void Answer_StateWaitButton();
    void Answer_Update();
    void UpdateMoves();
    void DrawPanels();
    void CountMatches();
    void CountFlipping();
    void CheckSolved();
    void UpdateTouch();
    void ShowAllPanels();
    void FlipAt(int index);
    void DealPuzzle();
    void ScramblePanels();
    int HasDuplicateRows();
    void ClearGrid();
    void ResetRound();
    void Panel_StartAll();
    void Panel_StateFall(int index);
    void Panel_StateBlink(int idx);
    void Panel_StateFlip(int index);
    void Panel_StateIdle(int index);
    void Scene_StateGameOver();
    void Scene_StateResult();
    void Scene_StateShowAnswer();
    void Scene_StateRewind();
    void Scene_StateShowMisses();
    void Scene_StatePlay();
    void Scene_StateIntro();
    void Scene_StateInit();
};

typedef char dScMgPanel_c_size_must_be_0x4fec[sizeof(dScMgPanel_c) == 0x4fec ? 1 : -1];

#endif
