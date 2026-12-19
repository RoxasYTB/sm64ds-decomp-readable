#ifndef DSCMGTRAMPOLINE_C_H
#define DSCMGTRAMPOLINE_C_H
#include "minigame/dual_screen_3d_base.h"
#include "minigame/trampoline_mario_3d.h"
#include "minigame/trampoline_line.h"
#include "minigame/trampoline_score_popup.h"

struct dScMgTrampoline_DoorMark {
    s16 row;
    s16 timer;
    s32 active;
    s32 shown;

    void Init();
    void Hide();
    void Show(int side);
    void Update();
    void Render(int scrollY);
};
typedef char dScMgTrampoline_DoorMark_size_must_be_0xc[sizeof(dScMgTrampoline_DoorMark) == 0xc ? 1 : -1];

struct dScMgTrampoline_c : dScMgD3DBase_c {
    typedef void (dScMgTrampoline_c::*State)();

    dScMgTrampoline_c() {
        mDoorMark.Init();
    }

    virtual ~dScMgTrampoline_c() {}

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();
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
    void UpdateScroll();
    void InitDisplay();
    void InitBrush(int layer);
    s16  GetDoorSide();
    void SetDoorSide(short v);

    State mState;
    dMgTrmpln3DMario_c mMarios[4];
    TrmpLine mLines[3];
    TrmpScorePopup mScorePopups[5];
    dScMgTrampoline_DoorMark mDoorMark;
    int mTimer;
    s32 mScrollY;           
    s32 mScrollTargetY;
    s32 mScrollHoldTimer;   
    s32 mScrollOffsetY;
    s32 mArrow1X;           
    s32 mArrow2X;
    s32 mDragSoundHandle;   
    Vec2s mTouch;
    Vec2s mTouchStart;      
    s16 mInputEnabled;      
    s16 mDoorSide;          
    s16 mDoorSwitchTimer;
    s16 mDoorBlinkTimer;
    s16 mDoorBlinkPhase;    
    s16 mRoundOver;         
    u8  mTouching;
    u8  mTouchReleased;     
    u8  pad_5dc6[0x2];
};

typedef char
    dScMgTrampoline_c_State_size_must_be_0x8[sizeof(dScMgTrampoline_c::State) == 0x8 ? 1 : -1];
typedef char dScMgTrampoline_c_size_must_be_0x5dc8[sizeof(dScMgTrampoline_c) == 0x5dc8 ? 1 : -1];

#endif
