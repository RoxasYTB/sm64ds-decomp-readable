#ifndef DASETSE_C_H
#define DASETSE_C_H

#include "game/actor/game_actor.h"

struct daSetSE_c : dActor_c {
    u32 mSoundHandle;       

    virtual ~daSetSE_c() {}

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void OnPendingDestroy();
};

typedef char daSetSE_c_size_must_be_0xd8[
    sizeof(daSetSE_c) == 0xd8 ? 1 : -1];

#endif
