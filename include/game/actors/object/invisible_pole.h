#ifndef DABAR_C_H
#define DABAR_C_H

#include "game/actor/game_actor.h"
#include "engine/collision/hitbox_actor.h"

struct daBar_c : dActor_c {
    dCcAc_c m_clsn;

    virtual ~daBar_c()
    { }
    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 behavior();
    virtual s32 render();
    virtual void on_pending_destroy();
};

typedef char DaBarCSizeMustBe0x108[sizeof(daBar_c) == 0x108 ? 1 : -1];

#endif
