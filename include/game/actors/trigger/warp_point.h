#ifndef DAWARPKUN_C_H
#define DAWARPKUN_C_H

#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/collision/hitbox_actor.h"

struct daWarpkun_c : dActor_c {
    dCcAc_c     mdCcAc_c;

    virtual ~daWarpkun_c() {}

    virtual s32   InitResources();
    virtual s32   CleanupResources();
    virtual s32   Behavior();
    virtual s32   Render();
    virtual void  OnPendingDestroy();
};

typedef char daWarpkun_c_size_must_be_0x108[sizeof(daWarpkun_c) == 0x108 ? 1 : -1];

#endif
