#ifndef DACAMTAG_C_H
#define DACAMTAG_C_H

#include "game/actor/game_actor.h"

struct daCamTag_c : dActor_c {
    virtual ~daCamTag_c()
    { }

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 behavior();
    virtual s32 render();
    virtual void on_pending_destroy();
};

typedef char DaCamTagCSizeMustBe0xd4[sizeof(daCamTag_c) == 0xd4 ? 1 : -1];

#endif
