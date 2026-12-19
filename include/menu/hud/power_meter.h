#ifndef DMETER_C_H
#define DMETER_C_H

#include "base_types.h"
#include "game/framework/process_base.h"

struct dMeter_c : dBase_c {
    u8  pad_050[0x10];

    u16 mVsTimer;

    s16 mUnusedVsCount;
    s16 mUnusedVsTickTimer;

    u16 mVsTimerY;
    s16 mHealthMeterY;
    u16 mHealthMeterHoldTimer;
    u16 mHealthTickTimer;

    s16 mLifeCountX;

    s16 mStarCountX;

    u8  mUnusedHealthFlag;
    u8  mHealthMeterState;

    s8  mDigits[3];
    u8  pad_077[0x1];

    virtual ~dMeter_c() {}

    s32 InitResources();
    s32 Behavior();
    int Render();
    s32 CleanupResources();
    void CalculateDigits(unsigned short value);
    void OnPendingDestroy();

    void RenderCameraButtons();
    void RenderCoinCount();
    void RenderHealthMeter();
    void RenderLifeCount();
    void RenderRedCoins();
    void RenderSilverStars();
    void RenderStarCount();
    void RenderTimeTimer();
    void RenderVsTimer();
    void UpdateHealthMeter();
    void UpdateVsTimer();

    u8 mStarCountSlideIn;

    u8 pad_079[0x3];
};

typedef char HUD_size_must_be_0x7c[sizeof(dMeter_c) == 0x7c ? 1 : -1];

#endif
