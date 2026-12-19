#ifndef DACHROOM_C_H
#define DACHROOM_C_H

#include "game/actor/game_actor.h"

struct daChRoom_c : dActor_c {
    virtual ~daChRoom_c() {}

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void OnPendingDestroy();
};

typedef char daChRoom_c_size_must_be_0xd4[sizeof(daChRoom_c) == 0xd4 ? 1 : -1];

#endif
