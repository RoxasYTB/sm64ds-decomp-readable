#ifndef DSCMINIGM_C_H
#define DSCMINIGM_C_H
#include "game/scene/scene_base.h"

struct dScMiniGm_c : dScene_c {
    s32 mSubBgScrollX;
    u8  mPageFlipped;
    u8  pad_055[0x3];
    s32 mGroupBase;
    s32 mStartLevel;             

    s32 mUnusedWordA;
    s32 mGfxSlot;
    s32 mGfxSlots[9];
    s32 mArrowBobPhase;
    s32 mPrevPageTimer;
    s32 mNextPageTimer;
    s32 mExitTimer;
    s32 mIconBlinkPhase;
    s32 mScrollDelay;
    s32 mUnusedWordB;
    s32 mUnusedWordC;
    u8  mExiting;
    u8  pad_0ad[0x3];

    virtual ~dScMiniGm_c() {}

    virtual s32  InitResources();
    virtual s32  CleanupResources();
    virtual s32  Behavior();
    virtual s32  Render();
    virtual void OnPendingDestroy();

    void SetRecord(int, int, int);
    void ClearNew(int);
    void UpdatePageScroll();
    void UpdateExitButton();
    void UpdateGameSelect();
    void UpdatePageArrows();
    void UpdateGroupTabs();
    void DrawNewBadges();
    void DrawRecords();
    void LoadIconPalette(int);
    void LoadGroupIcons();
    void DrawNumber(int x, int y, int val);
    int HasSecondPage();
    int IsUnlocked(int n);
    int IsNew(int n);
    int GetSaveTable(int i);
    int GetRecord(int i, int slot);
    void SaveIfDirty();
};

typedef char dScMiniGm_c_size_must_be_0xb0[sizeof(dScMiniGm_c) == 0xb0 ? 1 : -1];

#endif
