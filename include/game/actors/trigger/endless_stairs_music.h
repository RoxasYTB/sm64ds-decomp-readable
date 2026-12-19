#ifndef DAMUGENBGM_C_H
#define DAMUGENBGM_C_H

#include "game/actor/game_actor.h"

struct Fog;

struct daMugenBGM_c : dActor_c {
    virtual ~daMugenBGM_c()
    { }

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void on_pending_destroy();

    static Fog* get_active_fog();
};

typedef char DaMugenBGMCSizeMustBe0xd4[sizeof(daMugenBGM_c) == 0xd4 ? 1 : -1];

#endif
