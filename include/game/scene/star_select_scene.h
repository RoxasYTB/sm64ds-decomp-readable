#ifndef DSCSTARSEL_C_H
#define DSCSTARSEL_C_H

#include "game/scene/scene_base.h"
#include "engine/model/model_simple.h"

struct dScStarSel_c : dScene_c {
    s32 mFaceScaleX;
    s32 mFaceScaleY;

    s32 mIconScaleX;
    s32 mIconScaleY;
    s32 mIdleIconScale;
    dExtSimpleModel_c models[2]; 

    u16 mPlateRepeatTimer;
    u16 mCharRepeatTimer;

    u16 mBounceDelay;

    s16 mPromptYOffset;
    s16 mBounceVelocity;
    s16 mBounceLaunch;

    s16 mFaceAngle;
    s16 mPulseAngle;
    u8 mPlateCount;
    u8 mSelectedPlate;

    u8 mLifeIcon;

    u8 mPlatePressTimer;
    u8 mPickPressTimer;

    u8 mExitDelay;

    u8 mPlateX[7];
    s8 mDigits[3];
    u8 mCharX[3];
    u8 pad_127;
    u8 mCharY[3];
    u8 mFaceY;
    u8 mCharSprite[3];
    u8 pad_12f;

    u8 mStripMode;

    u8 mPlateMask;
    u8 mPickedChar;

    u8 mCursorTarget;
    u8 mCharCursor;

    u8 mCursorShown;
    u8 mBouncePhase;
    u8 mFaceAnimStep;
    u8 pad_138;
    u8 mAnimMode;
    u8 mAnimFlip;
    u8 pad_13b;

    virtual ~dScStarSel_c();

    virtual s32  InitResources();
    virtual s32  CleanupResources();
    virtual s32  Behavior();
    virtual s32  Render();
    virtual void OnPendingDestroy();

    s32 GetCharacterSlot(u32 chr);
    s32 GetCursorCharacter();
    void RenderCoinScore();
    void RenderStarCount();
    void CalculateDigits(s32 value);
    void RenderLifeCount();
    void UpdateCharacterSelect();
};

typedef char dScStarSel_c_size_must_be_0x13c[sizeof(dScStarSel_c) == 0x13c ? 1 : -1];

#endif
