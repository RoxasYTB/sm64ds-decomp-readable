#ifndef DAOBJWLSUBMARINE_C_H
#define DAOBJWLSUBMARINE_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

struct daObjWlSubmarine_c : dBgActor_c {
    virtual ~daObjWlSubmarine_c();

    virtual s32   init_resources();
    virtual s32   cleanup_resources();
    virtual s32   Render();
};

typedef char DaObjWlSubmarineCSizeMustBe0x320[sizeof(daObjWlSubmarine_c) == 0x320 ? 1 : -1];

#endif
