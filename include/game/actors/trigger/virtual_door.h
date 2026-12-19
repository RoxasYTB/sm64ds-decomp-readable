#ifndef DACHROOM_C_H
#define DACHROOM_C_H

#include "game/actor/game_actor.h"

struct daChRoom_c : dActor_c {
    virtual ~daChRoom_c()
    { }

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 behavior();
    virtual s32 render();
    virtual void on_pending_destroy();
};

typedef char DaChRoomCSizeMustBe0xd4[sizeof(daChRoom_c) == 0xd4 ? 1 : -1];

#endif
