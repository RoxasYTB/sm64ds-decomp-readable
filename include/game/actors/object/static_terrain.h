#ifndef DAOBJSIMPLEBG_C_H
#define DAOBJSIMPLEBG_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

struct daObjSimpleBg_c : dBgActor_c {
    u8 m_variant;

    virtual ~daObjSimpleBg_c();

    int behavior();
    int cleanup_resources();
    int init_resources();
    int render();
};

typedef char DaObjSimpleBgCSizeMustBe0x320[sizeof(daObjSimpleBg_c) == 0x320 ? 1 : -1];

#endif
