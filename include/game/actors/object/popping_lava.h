#ifndef DAOBJLAVA_C_H
#define DAOBJLAVA_C_H

#include "base_types.h"
#include "game/actor/game_actor.h"

struct daObjLava_c : dActor_c {
    u32 m_effect_handle;

    virtual ~daObjLava_c()
    { }
    virtual s32 init_resources();
    virtual s32 Behavior();
};

typedef char DaObjLavaCSizeMustBe0xd8[sizeof(daObjLava_c) == 0xd8 ? 1 : -1];

#endif
