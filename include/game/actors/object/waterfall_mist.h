#ifndef DAOBJWATERFALL_C_H
#define DAOBJWATERFALL_C_H

#include "base_types.h"
#include "game/actor/game_actor.h"

struct daObjWaterfall_c : dActor_c {
    u16 mParticleID;
    u8 pad_0d6[0x2];

    u32 m_particle_handle;

    virtual ~daObjWaterfall_c()
    { }
    virtual s32 init_resources();
    virtual s32 Behavior();
};

typedef char DaObjWaterfallCSizeMustBe0xdc[sizeof(daObjWaterfall_c) == 0xdc ? 1 : -1];

#endif
