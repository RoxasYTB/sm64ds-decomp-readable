#ifndef DSCMG3DESP_C_H
#define DSCMG3DESP_C_H
#include "minigame/single_screen_3d_base.h"
#include "engine/model/model_simple.h"
#include "minigame/psyche_out_model.h"
#include "engine/model/model_texture_srt.h"

struct dScMg3DEsp_c : dScMgSingle3DBase_c {
    struct Card {
        s32 mX;
        s32 mY;
        s32 mSpeed;
        u16 mTimer;
        u16 mAngle;
        u8 mActive;
        u8 mState;
        u8 mVisible;
        u8 mFace;
        u8 mPriority;
        u8 pad_15[3];
    };

    struct Row {
        s32 mX;
        s32 mY;
        s32 mScale;
        u16 mTimer;
        u8 pad_0e[2];
        u8 mActive;
        u8 mState;
        u8 mVisible;
        u8 mPriority;
    };

    struct Slot {
        s32 mX;
        s32 mY;
        s32 mVelX;
        s32 mVelY;
        u16 mLife;
        u16 mDelay;
        u16 mPushTime;
        u16 mWait;
        u8 mActive;
        u8 mAccel;
        u8 mGravity;
        u8 mFrame;
        u8 mVisible;
        u8 mState;
        u8 mType;      
        u8 pad_1f;
    };

    virtual ~dScMg3DEsp_c();
    virtual void StartRound(int arg);
    virtual void OnNewRecord();

    dExtSimpleModel_c mModel1;
    dExtSimpleModel_c mModel2;
    dMg3DEspModel_c mEspModel;
    dExtAnmTexSRT_c mTextureTransformer;
    Card mCards[5];
    Row mRows[3];
    static const int SLOT_NUM = 20;
    Slot mSlots[SLOT_NUM];
    s32 mRoundState;
    s32 mPhase;
    s32 mDifficulty;
    u16 mTimer;
    u16 mFadeTick;
    u16 mIdleTimer;
    u8  mFade;
    u8  mTouched;
    u8  mCorrect;
    u8  mTarget;
    u8  mFlashMode;
    u8  mFlashStep;
    u8  mFlashBeats;
    u8  mDone;
    u8  pad_5556[0x2];

    s32 InitResources();
    s32 CleanupResources();
    s32 Behavior();
    s32 Render();

    void Wait();
    void Play();
    void Results();

    void Deal();
    void Fade();
    void Await();
    void Resolve();

    void UpdateFlash();
    void FlashOnce();
    void FlashSync();
    void FlashQuick();

    void UpdateCards();
    void CardSeek(int i);
    void CardTouch(int i);
    void CardExit(int i);
    void DealCards();
    void ClearCards();
    void RenderCards();
    void SpawnRows(int i);

    void UpdateRows();
    void RowWait(int i);
    void RowDecay(int i);
    void RowFade(int i);
    void RenderRows();

    void UpdateSlots();
    void SlotWait(int i);
    void SlotFall(int i);
    void SlotSetup(int i);
    void SlotRise(int i);
    void SlotKick(int i);
    void SlotDampen(int i);
    void ResetSlots();
    void RenderSlots();

    void SetDifficulty();
    void ResetRound();
    void DrawBanner();
};

typedef char dScMg3DEsp_c_size_must_be_0x5558[sizeof(dScMg3DEsp_c) == 0x5558 ? 1 : -1];
typedef char dScMg3DEsp_c_Card_size_must_be_0x18[sizeof(dScMg3DEsp_c::Card) == 0x18 ? 1 : -1];
typedef char dScMg3DEsp_c_Row_size_must_be_0x14[sizeof(dScMg3DEsp_c::Row) == 0x14 ? 1 : -1];
typedef char dScMg3DEsp_c_Slot_size_must_be_0x20[sizeof(dScMg3DEsp_c::Slot) == 0x20 ? 1 : -1];

#endif
