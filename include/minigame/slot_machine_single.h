#ifndef DSCMGSLOT1_C_H
#define DSCMGSLOT1_C_H
#include "minigame/minigame_scene_base.h"

struct SlotBlink {
    s16 mX;
    s16 mY;
    s32 mTimer;
    u8 mVisible;

    void Start(s16, s16);
    void Draw();
    void Tick();
    void Clear();
};

struct SlotLamp {
    s32 mTimer;
    u8 mOn;

    void Start();
    void Tick();
    void Clear();
};

struct dScMgSlot1_c : dScMgBase_c {
    struct betIcon_c : dThIcon_c {
        betIcon_c() {}
        ~betIcon_c() {}
        virtual void Behavior();
        virtual void Render();
        void ArmPayout(int);
        void OnTouch();
        void Reset();
        void Place();
    };

    dScMgSlot1_c();
    virtual ~dScMgSlot1_c();
    virtual s32 InitResources();
    virtual s32 Behavior();
    virtual s32 Render();

    virtual void StartRound(int arg);
    virtual void OpenMenu();
    virtual void CloseMenu();
    int SlotReels_CheckStopped();
    void InitHud();

    betIcon_c mBetIcon;
    SlotBlink mMatchBlink;
    SlotBlink mWildBlink;
    SlotLamp mPayoutLamp;
    u32 mReelScroll[3];
    s32 mSpinSoundHandle;
    s32 mState;
    s32 mPayoutMultiplier;
    s32 mStartCredits;
    u8 mReelStrip[3][21];
    u8 mSymbolIndex[3];
    u8 mReelSpinning[3];
    u8 mStoppedReelCount;
    s8 mPrevMatchedSymbol; 
    u8 mUnusedFlag;
    u8 mSpeedTableOffset;
    u8 mMatchedSymbol;
    u8 mHasMatch;
    u8 mWildCount;
    u8 mStateTimer;
    u8 pad_470d[0x3];
};

typedef char dScMgSlot1_c_size_must_be_0x4710[sizeof(dScMgSlot1_c) == 0x4710 ? 1 : -1];

#endif
