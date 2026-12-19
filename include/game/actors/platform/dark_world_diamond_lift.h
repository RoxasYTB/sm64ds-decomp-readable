#ifndef DAOBJKM1_UKISHIMA_C_H
#define DAOBJKM1_UKISHIMA_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

struct daObjKm1_Ukishima_c : dBgActor_c {
    u8 m_turn_timer;

    virtual ~daObjKm1_Ukishima_c() {}

    virtual s32   init_resources();
    virtual s32   cleanup_resources();
    virtual s32   Behavior();
    virtual s32   Render();
};

typedef char DaObjKm1UkishimaCSizeMustBe0x320[sizeof(daObjKm1_Ukishima_c) == 0x320 ? 1 : -1];

#endif
