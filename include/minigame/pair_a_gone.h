#ifndef DSCMGMCARLO2_C_H
#define DSCMGMCARLO2_C_H
#include "minigame/single_screen_3d_base.h"
#include "minigame/card_dealer.h"
#include "engine/math/vector_2d.h"

struct dMgMCarlo2CardObj_c {
    dMgMCarlo2CardObj_c();
    ~dMgMCarlo2CardObj_c();

    virtual void Render();
    virtual void Update(int event);

    int  HitTest();
    int  IsPairWith(dMgMCarlo2CardObj_c *other);
    void FlipAway(int n);
    void DealIn(int slot);
    void Init(int slot);

    dMgMCarlo2CardObj_c *mPrev;
    dMgMCarlo2CardObj_c *mNext;
    Vector2 mPos;
    Vector2 mTarget;
    Vector2 mStep;
    s32 mLift;
    s16 mDealDelay;
    s16 mSlot;
    u8  mFace;
    u8  mState;
    u8  mVisible;
    u8  pad_2f;
};

typedef char dMgMCarlo2CardObj_c_size_must_be_0x30[sizeof(dMgMCarlo2CardObj_c) == 0x30 ? 1 : -1];

struct dScMgMCarlo2_c : dScMgSingle3DBase_c {
    virtual ~dScMgMCarlo2_c() {}

    Dealer mDealer;
    dMgMCarlo2CardObj_c mArray[0x28];
    s16 mRoundState;
    s16 mTimer;
    u8  pad_592c[0x2];
    s16 mDealCount;

    s32 InitResources();
    s32 Behavior();
    s32 Render();
    virtual void StartRound(int arg);
    virtual int  CanEndState(int mode);
    s32 CleanupResources();

    static void UpdateBoard();
    static void FlipDealtCards();
    static int  DrawCardValue();
    static int  BoardReady();
    static int  BoardBusy();
    static int  HasRemovablePair();
    static void SetupBoard(dMgMCarlo2CardObj_c *cards);
};

typedef char dScMgMCarlo2_c_size_must_be_0x5930[sizeof(dScMgMCarlo2_c) == 0x5930 ? 1 : -1];

#endif
