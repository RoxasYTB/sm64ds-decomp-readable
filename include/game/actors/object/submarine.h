#ifndef DAOBJWLSUBMARINE_C_H
#define DAOBJWLSUBMARINE_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

struct daObjWlSubmarine_c : dBgActor_c {
    virtual ~daObjWlSubmarine_c();

    virtual s32   InitResources();
    virtual s32   CleanupResources();
    virtual s32   Render();
};

typedef char daObjWlSubmarine_c_size_must_be_0x320[sizeof(daObjWlSubmarine_c) == 0x320 ? 1 : -1];

#endif
