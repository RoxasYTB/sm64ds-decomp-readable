#ifndef DSCMGCUP_C_H
#define DSCMGCUP_C_H
#include "minigame/single_screen_3d_base.h"
#include "minigame/minigame_presenter.h"
#include "engine/math/vector_2d.h"

struct OamAttr;

struct CupFx {
    CupFx();
    ~CupFx();

    void Move(int dx, int dy);
    void Draw();
    void Update();
    void Init(int kind, int x, int y, s8 cup);

    s32 x;
    s32 y;
    s32 vx;
    s32 vy;
    u8 pad_10[2];
    s8 frame;
    u8 row;
    u8 delay;
    u8 active;
    u8 kind;
    s8 cup;
};

typedef char CupFx_size_must_be_0x18[sizeof(CupFx) == 0x18 ? 1 : -1];

struct dScMgCup_c : dScMgSingle3DBase_c {
    dScMgCup_c();
    virtual ~dScMgCup_c();

    void StateSetup();
    void StatePrepareShuffle();
    void StateShuffle();
    void StateWaitForInput();
    void StateSelect();
    void StateResult();
    void StateFinish();
    void StateIdle();
    s32 InitResources();
    virtual void StartRound(int arg);
    virtual void OnNewRecord();
    s32 Behavior();
    s32 Render();

    void PlayAnimSound(int anim, int frame, int cup);
    void DrawOamList(OamAttr *list, int x, int y, int scale, int content);
    void UpdateAnim(int cup);
    void SetupSwap();

    Presenter mModel;
    u8 pad_50e4[4];
    CupFx mFx[0x20];
    Vector2 mCup[3];
    Vector2 mMid;
    s32 mHalfX;
    s32 mCupScale[3];
    s32 mState;
    s32 mTimer;
    s32 mCupAtSlot[3];
    s32 mSwapSlotA;
    s32 mSwapSlotB;
    s32 mAnim[3];
    s32 mFrame[3];
    s32 mTick[3];
    s32 mShuffleSound;
    u16 mShuffleAngle;
    s16 mShuffleSpeed;
    u8 mSwapsRemaining;
    u8 mRoundRow;
    u8 mCupContents[3];
    u8 mRevealRequested[3];
    u8 mTargetContent;
    u8 mCorrect;
    u8 mFakeOut;
    u8 mSparkleShuffles;
    u8 mFakeOutAt;
    u8 mRevealCup;
    u8 pad_546e[2];
};

typedef char dScMgCup_c_size_must_be_0x5470[sizeof(dScMgCup_c) == 0x5470 ? 1 : -1];

#endif
