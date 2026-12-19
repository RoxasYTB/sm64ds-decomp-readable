#ifndef DSCMGCARD_C_H
#define DSCMGCARD_C_H
#include "minigame/single_screen_3d_base.h"
#include "minigame/card_dealer.h"
#include "engine/math/vector_2d.h"

struct dMgCardObj_c {
    ~dMgCardObj_c();

    virtual void Render();
    virtual void Update();
    virtual s32 GetOffscreenY();

    void DealIn(const s32 *src);
    void Redeal();
    void SetHome(s32 n);
    void FlyOff();

    Vector2 mPos;
    Vector2 mTarget;
    Vector2 mStep;
    Vector2 mHome;
    s32 mLift;
    s16 mFlyDelay;
    u8  mValue;
    u8  mState;
    u8  mLiftFlag;
    u8  mComboFlag;
    u8  pad_2e[0x2];
};

struct dMgDilarCardObj_c : dMgCardObj_c {
    ~dMgDilarCardObj_c();

    virtual void Render();
    virtual void Update();
    virtual s32 GetOffscreenY();
};

typedef char dMgCardObj_c_size_must_be_0x30[sizeof(dMgCardObj_c) == 0x30 ? 1 : -1];
typedef char dMgDilarCardObj_c_size_must_be_0x30[sizeof(dMgDilarCardObj_c) == 0x30 ? 1 : -1];

struct dScMgCard_c : dScMgSingle3DBase_c {
    virtual ~dScMgCard_c() {}

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void StartRound(int arg);
    virtual int  CanEndState(int mode);

    virtual void OnDealDone();

    void UpdateState();
    void RenderHud();

    static int  CompareHands(const dMgCardObj_c *a, const dMgCardObj_c *b);
    static int  EvaluateHand(const dMgCardObj_c *hand, s16 *out);
    static void MarkSingles(dMgCardObj_c *hand);
    static int  ArrangeHand(dMgCardObj_c *hand);
    static void SettleHand(dMgCardObj_c *hand);
    static int  AllLifted(const dMgCardObj_c *hand);
    static int  AllInState(const dMgCardObj_c *hand, int state);
    static int  CountInState(const dMgCardObj_c *hand, int state);
    static int  FindInState(const dMgCardObj_c *hand, int state);
    static int  DrawCardValue();
    static void FillWeights(int v);

    Dealer mDealer;
    dMgCardObj_c mArray1[5];
    dMgDilarCardObj_c mArray2[5];
    s16 mState;              
    s16 mStateTimer;         

    s16 mDealCount;
    s16 mPlayerHandFace;
    s16 mPlayerHandFace2;
    s16 mDealerHandFace;
    s16 mDealerHandFace2;
    s16 mFrameCounter;       
    s16 mScore;              
    s8  mUnusedFlag;
    u8  pad_539b[0x1];
};

typedef char dScMgCard_c_size_must_be_0x539c[sizeof(dScMgCard_c) == 0x539c ? 1 : -1];

#endif
