#ifndef DSCTITLE_C_H
#define DSCTITLE_C_H

#include "game/scene/scene_base.h"

struct dScTitle_c : dScene_c {
    u16 mRepeatDelay;

    virtual ~dScTitle_c() {}

    virtual s32  InitResources();
    virtual s32  CleanupResources();
    virtual s32  Behavior();
    virtual s32  Render();
    virtual void OnPendingDestroy();
    void TitleScrollLevelList();
};

typedef char dScTitle_c_size_must_be_0x54[sizeof(dScTitle_c) == 0x54 ? 1 : -1];

#endif
