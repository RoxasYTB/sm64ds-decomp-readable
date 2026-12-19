#ifndef DSCMGMCARLO_C_H
#define DSCMGMCARLO_C_H
#include "minigame/single_screen_3d_base.h"
#include "minigame/card_dealer.h"
#include "engine/math/vector_2d.h"

struct dMgMCarloCardObj_c {
    dMgMCarloCardObj_c();
    ~dMgMCarloCardObj_c();

    virtual void Render();
    virtual void Update(int event);

    int HitTest();
    int IsPairWith(dMgMCarloCardObj_c *other);
    void FlipAway(int n);
    void DealIn(int m);
    void Init(int n);

    dMgMCarloCardObj_c *mPrev;
    dMgMCarloCardObj_c *mNext;
    Vector2 mPos;
    Vector2 mTarget;
    Vector2 mStep;
    s32 mLift;
    s16 mDealDelay;
    s16 mSlot;
    u8 mFace;
    u8 mState;
    u8 mVisible;
    u8 pad_2f;
};

typedef char dMgMCarloCardObj_c_size_must_be_0x30[sizeof(dMgMCarloCardObj_c) == 0x30 ? 1 : -1];

struct dScMgMCarlo_c : dScMgSingle3DBase_c {
    enum RoundState {
        STATE_START_PROMPT = 1,
        STATE_INITIAL_DEAL,
        STATE_PLAY,
        STATE_FREE_GFX,
        STATE_WAIT_DEALER,
        STATE_HIDE_CARDS,
        STATE_FLIP_CARDS,
        STATE_EXIT_DELAY
    };

    virtual ~dScMgMCarlo_c() {}

    s32 InitResources();
    s32 Render();
    virtual void StartRound(int arg);
    virtual int CanEndState(int mode);
    s32 Behavior();

    static void UpdateBoard();
    static void FlipDealtCards();
    static int DrawCardValue();
    static int BoardReady();
    static int BoardBusy();
    static int HasRemovablePair();
    static void SetupBoard(dMgMCarloCardObj_c *cards);
    void RenderHud();

    Dealer mDealer;
    dMgMCarloCardObj_c mArray[0x50];
    s16 mRoundState;
    s16 mRoundTimer;
    u8 pad_60ac[0x2];
    s16 mRoundProgress;
};

typedef char dScMgMCarlo_c_size_must_be_0x60b0[sizeof(dScMgMCarlo_c) == 0x60b0 ? 1 : -1];

#endif
