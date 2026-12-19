#ifndef DASETSE_C_H
#define DASETSE_C_H

#include "game/actor/game_actor.h"

struct daSetSE_c : dActor_c {
    u32 m_sound_handle;       

    virtual ~daSetSE_c() {}

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void on_pending_destroy();
};

typedef char DaSetSECSizeMustBe0xd8[
    sizeof(daSetSE_c) == 0xd8 ? 1 : -1];

#endif
