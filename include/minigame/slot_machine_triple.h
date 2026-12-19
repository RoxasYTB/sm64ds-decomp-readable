#ifndef DSCMGSLOT3_C_H
#define DSCMGSLOT3_C_H
#include "minigame/single_screen_3d_base.h"
#include "minigame/minigame_mascot.h"

struct dScMgSlot3_c : dScMgSingle3DBase_c {
    dScMgSlot3_c();
    virtual ~dScMgSlot3_c();

    s32 InitResources();
    virtual void StartRound(int arg);
    virtual void SaveScreenForMenu();
    virtual void RestoreScreenFromMenu();
    virtual void InitMainScreenBg();
    s32 Behavior();
    s32 Render();

    void ReelDigits(int);
    void StateDone();
    void StateGameOver();
    void StateWait();
    void StatePayout();
    void StateJudge();
    void StateSpin();
    void StateIntro();

    Mascot mMascot;
    s32 mReelPos[3];         
    s32 mReelPeriod;
    s32 mReelWinPos[3];      
    s32 mState;              
    s32 mReelDifficulty;
    s32 mSpinSoundHandle;
    s32 mReelDrawY;          
    s32 mWinColumn;          
    s32 mPayoutRemaining;
    u16 mLamp1Angle;
    u16 mLamp2Angle;
    u8 mReelStrip[3][5];     
    u8 mReelSpinning[3];
    u8 mReelStopped[3];
    u8 mResultSymbols[3][3];
    u8 mStripLength;
    u8 mWinSymbol;           
    u8 mNextWinSymbol;
    u8 mStoppedReelCount;
    u8 mStateTimer;
    u8 mFrameCounter;        
    u8 mReelReverse[3];
    u8 pad_5043[0x1];
};

typedef char dScMgSlot3_c_size_must_be_0x5044[sizeof(dScMgSlot3_c) == 0x5044 ? 1 : -1];

#endif
