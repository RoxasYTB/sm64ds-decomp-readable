#ifndef DSCGAMEOVER_C_H
#define DSCGAMEOVER_C_H

#include "game/scene/scene_base.h"

struct dScGameOver_c : dScene_c {
    s16 mGlyphX[8];
    s16 mGlyphY[8];
    u16 mGlyphDelay[8];
    s16 mGlyphUnused[8]; 

    u8 mCursorState;
    u8 mSelection;
    u8 mCommitTimer;
    u8 mFlashTimer;
    u8 mIntroPhase;
    u8 pad_095[0x3];

    virtual ~dScGameOver_c() {}

    virtual s32  InitResources();
    virtual s32  CleanupResources();
    virtual s32  Behavior();
    virtual s32  Render();
    virtual void OnPendingDestroy();

    void UpdateIntro();
    void UpdateButtonPalettes(int unselectAll);
};

typedef char dScGameOver_c_size_must_be_0x98[sizeof(dScGameOver_c) == 0x98 ? 1 : -1];

#endif
