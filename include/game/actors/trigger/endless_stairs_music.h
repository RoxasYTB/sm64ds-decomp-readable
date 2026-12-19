#ifndef DAMUGENBGM_C_H
#define DAMUGENBGM_C_H

#include "game/actor/game_actor.h"

struct DistanceFog;

struct daMugenBGM_c : dActor_c {
    virtual ~daMugenBGM_c()
    { }

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 behavior();
    virtual s32 render();
    virtual void on_pending_destroy();

    static DistanceFog* get_active_fog();
};

typedef char DaMugenBGMCSizeMustBe0xd4[sizeof(daMugenBGM_c) == 0xd4 ? 1 : -1];

#endif
