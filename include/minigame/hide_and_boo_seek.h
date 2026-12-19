#ifndef DSCMGTERESA_C_H
#define DSCMGTERESA_C_H
#include "minigame/minigame_scene_base.h"

struct dScMgTeresa_c : dScMgBase_c {
    struct SmallBoo {
        s32 mX;
        s32 mY;
        s32 mSpeed;
        u16 mHeading;
        u16 mTimer;
        u16 mAnimTimer;
        u16 mTurnTimer;  

        u16 mDelay;
        u8  mFade;
        u8  mInPlay;
        u8  mState;
        u8 mSettled;     

        u8  mVisible;
        u8  mPriority;
        u8  mFound;
        u8  mFrame;
        u8  mAnim;
        u8  mKind;
        u8  mFoundOrder;
        u8 mPlaySettleSound;
        u8  pad_22[0x2];
    };

    struct Exclaim {
        s32 x;
        s32 y;
        u8  timer;
        u8  active;
        u8  visible;
        u8  pad0b;
    };

    struct VanishPuff {
        s32 x;
        s32 y;
        u16 timer;
        u16 pad0a;
        u8 frame;
        u8  active;
        u8  visible;
        u8  pad0f;
    };

    struct FoundNumber {
        s32 x;
        s32 y;
        s32 vy;
        s32 timer;
        u8  active;
        u8  visible;
        u8 sprite;
        u8  state;
    };

    struct Reveal {
        s32 x;
        s32 y;
        s32 vx;
        s32 vy;
        u16 angle;
        u16 frameTimer;
        u16 timer;
        u16 pad16;
        u8  sprite;
        u8  visible;
        u8  state;
        u8  unusedFlag;
        u8  active;
        u8  frame;
        u8 phase;
        u8  pad1f;
    };

    struct Marker {
        s32 x;
        s32 y;
        u8  active;
        u8  visible;
        u8  pad0a[0x2];
    };

    struct BigBoo {
        s32 x;
        s32 y;
        s32 xVel;
        s32 yVel;
        u16 frameTimer;
        u16 wait;
        u8 active;
        u8 state;
        u8 shown;
        u8 frame;
        u8 moveRight;
        u8 done;
        u8 pad1a[2];
    };

    virtual ~dScMgTeresa_c();
    virtual s32 InitResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void StartRound(int arg);
    virtual void OnNewRecord();
    virtual void PaintSquare(int cx, int cy, int colour, int size);

    void BigBoo_ShowResult();
    void BigBoo_SetDone();
    void BigBoo_Draw();
    void BigBoo_StateResult(int idx);
    void BigBoo_StateGone(int);
    void BigBoo_StateRemove(int index);
    void BigBoo_StateExit(int i);
    void BigBoo_StateOffscreen(int idx);
    void BigBoo_StateFlyRight(int i);
    void BigBoo_StateFlyLeft(int i);
    void BigBoo_StateHover(int i);
    void BigBoo_StateDropIn(int i);
    void BigBoo_Update();
    void BigBoo_Start();
    void BigBoo_Hide();
    void StepBg3Scroll();
    void Marker_Draw();
    void Marker_Update();
    void Marker_Show();
    void Marker_Hide();
    void Reveal_Draw();
    void Reveal_StateFinish(int idx);
    void Reveal_StateDipAndRise(int i);
    void Reveal_StateAnimate(int i);
    void Reveal_StateSlideIn(int i);
    void Reveal_StateStart(int i);
    void Reveal_Update();
    void Reveal_Start();
    void Reveal_Hide();
    void FoundNumber_DrawAll();
    void FoundNumber_ClearAll();
    int FoundNumber_CountBusy();
    void FoundNumber_UpdateAll();
    void FoundNumber_Spawn(int i);
    void FoundNumber_SpawnForFound();
    void VanishPuff_DrawAll();
    void VanishPuff_UpdateAll();
    void VanishPuff_Spawn(int param);
    void DrawCountdown();
    void UpdateCountdown();
    void StartCountdown();
    void Exclaim_DrawAll();
    void Exclaim_UpdateAll();
    void Exclaim_Spawn(int idx);
    void CheckRevealDone();
    void CheckRoundEnd();
    void DrawBoos();
    void AreBoosSettled();
    void TouchTestBoo(int idx);
    void CountRubbedTiles(int idx);
    void MoveBoo(int i);
    void Boo_StateFadeAway(int i);
    void Boo_StateFadeIn(int i);
    void Boo_StateFound(int idx);
    void Boo_StateHiddenTimed(int idx);
    void Boo_StateHidden(int i);
    void Boo_StateFadeOut(int i);
    void BounceBooOffWalls(int i);
    void StepBoo(int i);
    void StartBoosHiding();
    void Boo_StateFly(int i);
    void Boo_StateAppear(int idx);
    void AnimateBoo(int i);
    void UpdateBoos();
    void SpawnBoos();
    void UpdateRubbing();
    void ReadRubTouch();
    void ResetRound();
    void Scene_StateResult();
    void Scene_StateRoundEnd();
    void Scene_StatePlay();
    void Scene_StateReveal();
    void Scene_StateInit();

    static const int BOO_NUM = 16;
    SmallBoo mBoos[BOO_NUM];
    static const int EXCLAIM_NUM = 16;
    Exclaim mExclaims[EXCLAIM_NUM];
    static const int VANISH_PUFF_NUM = 16;
    VanishPuff mVanishPuffs[VANISH_PUFF_NUM];
    static const int FOUND_NUMBER_NUM = 16;
    FoundNumber mFoundNumbers[FOUND_NUMBER_NUM];

    Reveal     mReveal[1];
    Marker     mMarker;

    BigBoo mBigBoo[1];
    s32 mSceneState;
    s32 mRubX;
    s32 mRubY;

    s32 mRubPrevX;
    s32 mRubPrevY;
    s32 pad_4bfc;
    s32 pad_4c00;
    u8 pad_4c04[0x4];
    s32 mRubSound;

    u16 mSceneTimer;

    u16 mBg3FlashTimer;
    u16 pad_4c10;
    u8 pad_4c12[0x2];

    u16 mTimeLeft;
    u16 mBannerTimer;    
    u16 mBg3FlashTick;
    u8 mCountdownFrames;
    u8 mCountdownShown;  
    u8 mCountdownRunning;
    u8 mRubTouching;
    u8 pad_4c1e[0x1];

    u8 mRoundCleared;

    u8 mRevealDone;
    u8  mFoundCount;
    u8  mLastSettledBoo;
    u8 mBooPattern;
    u8 mBg3FlashStep;
    u8  mBooCount;
    u8  mFirstFoundBoo;
    u8 mRubLocked;
};

typedef char dScMgTeresa_c_Reveal_size_must_be_0x20[sizeof(dScMgTeresa_c::Reveal) == 0x20 ? 1 : -1];
typedef char dScMgTeresa_c_BigBoo_size_must_be_0x1c[sizeof(dScMgTeresa_c::BigBoo) == 0x1c ? 1 : -1];
typedef char dScMgTeresa_c_Marker_size_must_be_0xc[sizeof(dScMgTeresa_c::Marker) == 0xc ? 1 : -1];
typedef char dScMgTeresa_c_Exclaim_size_must_be_0xc[sizeof(dScMgTeresa_c::Exclaim) == 0xc ? 1 : -1];
typedef char
    dScMgTeresa_c_VanishPuff_size_must_be_0x10[sizeof(dScMgTeresa_c::VanishPuff) == 0x10 ? 1 : -1];
typedef char dScMgTeresa_c_FoundNumber_size_must_be_0x14[sizeof(dScMgTeresa_c::FoundNumber) == 0x14
                                                             ? 1
                                                             : -1];
typedef char dScMgTeresa_c_SmallBoo_size_must_be_0x24[sizeof(dScMgTeresa_c::SmallBoo) == 0x24 ? 1 : -1];
typedef char dScMgTeresa_c_size_must_be_0x4c28[sizeof(struct dScMgTeresa_c) == 0x4c28 ? 1 : -1];

#endif
