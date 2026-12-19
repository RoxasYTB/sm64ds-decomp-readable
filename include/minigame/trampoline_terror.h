#ifndef DSCMGTRAMPOLINE2_C_H
#define DSCMGTRAMPOLINE2_C_H
#include "minigame/dual_screen_3d_base.h"
#include "minigame/trampoline_mario_model.h"
#include "minigame/trampoline_line.h"
#include "minigame/trampoline_item.h"
#include "minigame/bounce_score_popup.h"
#include "minigame/trampoline_spinner.h"
#include "minigame/trampoline_score_popup.h"

struct dScMgTrampoline2_c : dScMgD3DBase_c {
    typedef void (dScMgTrampoline2_c::*State)();

    virtual ~dScMgTrampoline2_c() {}
    virtual void StartRound(int arg);
    virtual int  CanEndState(int mode);
    virtual int  OnGraphCallback0();
    virtual int  OnGraphCallback2();
    virtual int  OnGraphCallback3();
    virtual void PaintSquare(int cx, int cy, int colour, int size);

    void StateDone();
    void StateWaitExit();
    void StateResults();
    void StatePlay();
    void StateIntro();

    void BeginResults();
    void BeginPlay();
    void BeginIntro();

    void UpdateTouchInput();
    void SpawnWave();
    void InitDisplay();
    void InitBrush(int layer);

    State mState;
    dMgTrmpln2Mario_c mMarios[5];
    TrmpLine mLines[3];
    TrmpItem mItems[0xa];
    Jump2Popup mPopups[0xa];
    Trmp2Spinner mSpinners[0x14];
    u32 mParticleID;
    int mRamp;                
    u8  pad_7acc[0x4];
    TrmpScorePopup mScorePopups[5];
    int mTimer;
    int mPattern;
    int mDragSoundHandle;
    int mScoreGate;
    int mScriptDone;
    int mWaveStep;
    Vec2s mTouch;
    Vec2s mTouchStart;        
    s16 mInputEnabled;        
    u8  pad_7ba6[2];
    s16 mRoundOver;
    u8  mTouching;
    u8  mTouchReleased;

    s32 InitResources();
    s32 CleanupResources();
    s32 Behavior();
    s32 Render();
};

typedef char
    dScMgTrampoline2_c_State_size_must_be_0x8[sizeof(dScMgTrampoline2_c::State) == 0x8 ? 1 : -1];
typedef char dScMgTrampoline2_c_size_must_be_0x7bac[sizeof(dScMgTrampoline2_c) == 0x7bac ? 1 : -1];

#endif
