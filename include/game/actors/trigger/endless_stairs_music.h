#ifndef DAMUGENBGM_C_H
#define DAMUGENBGM_C_H

#include "game/actor/game_actor.h"

struct Fog;

struct daMugenBGM_c : dActor_c {
    virtual ~daMugenBGM_c() {}

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void OnPendingDestroy();

    static Fog *GetActiveFog();
};

typedef char daMugenBGM_c_size_must_be_0xd4[sizeof(daMugenBGM_c) == 0xd4 ? 1 : -1];

#endif
