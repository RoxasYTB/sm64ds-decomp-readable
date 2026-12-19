#ifndef DABAR_C_H
#define DABAR_C_H

#include "game/actor/game_actor.h"
#include "engine/collision/hitbox_actor.h"

struct daBar_c : dActor_c {
    dCcAc_c mClsn;

    virtual ~daBar_c() {}
    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void OnPendingDestroy();
};

typedef char daBar_c_size_must_be_0x108[sizeof(daBar_c) == 0x108 ? 1 : -1];

#endif
