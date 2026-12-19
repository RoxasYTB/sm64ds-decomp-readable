#ifndef DAWARPKUN_C_H
#define DAWARPKUN_C_H

#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/collision/hitbox_actor.h"

struct daWarpkun_c : dActor_c {
    dCcAc_c     md_cc_ac_c;

    virtual ~daWarpkun_c() {}

    virtual s32   init_resources();
    virtual s32   cleanup_resources();
    virtual s32   Behavior();
    virtual s32   Render();
    virtual void  on_pending_destroy();
};

typedef char DaWarpkunCSizeMustBe0x108[sizeof(daWarpkun_c) == 0x108 ? 1 : -1];

#endif
