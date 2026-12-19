#ifndef MGBANNER_H
#define MGBANNER_H

#include "base_types.h"
#include "nitro/gx/gx_shared.h"

struct MgBanner;
typedef void (MgBanner::*ElemFn)();
typedef char ElemFn_size_must_be_0x8[sizeof(ElemFn) == 0x8 ? 1 : -1];
typedef char GXOamAttr_size_must_be_0x8[sizeof(GXOamAttr) == 0x8 ? 1 : -1];
struct MgBanner {
    ElemFn mBehavior;
    ElemFn mRender;
    s16 mX, mY;
    s16 mTargetX;
    s16 mTargetY;
    int mPriority;
    int mScreen;
    int mFileIndex;
    int mTimer;       
    int mTimerEnd;
    s16 mOamCount;
    s16 mStyle;
    s16 mGfxSlot;
    u16 mArrived;     
    GXOamAttr mOam[0x20]; 

    MgBanner();
    ~MgBanner() {}

    void DrawLevelNumber();
    void SetupNone();
    void DrawSpin();
    void UpdateSpin();
    void StartSpin();
    void UpdateDrop();
    void SetupDrop();
    void DrawWave();
    void UpdateWave();
    void StartWaveBurst();
    void DrawSqueeze();
    void UpdateFall();
    void SetupFall();
    void DrawPopSpinA();
    void DrawPopSpinB();
    void UpdatePopSpin();
    void SetupPopSpin();
    void DrawPressed();
    void UpdatePressed();
    void DrawPlain();
    void SetupZoom();
    void DrawZoomA();
    void DrawZoomB();
    void UpdateZoom();
    void SetupZoomBurst();
    void UpdateSlideFromRight();
    void SetupSlideFromRight();
    void UpdateSlideFromLeft();
    void SetupSlideFromLeft();
    void UpdateSlideFromBottom();
    void SetupSlideFromBottom();
    void UpdateSlideFromTop();
    void SetupSlideFromTop();
};
typedef char MgBanner_size_must_be_0x134[sizeof(MgBanner) == 0x134 ? 1 : -1];

#endif
