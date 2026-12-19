#ifndef DAOBJWLKOOPASHUTTER_C_H
#define DAOBJWLKOOPASHUTTER_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

struct daObjWlKoopaShutter_c : dBgActor_c {
    virtual ~daObjWlKoopaShutter_c();

    virtual s32   InitResources();
    virtual s32   CleanupResources();
    virtual s32   Behavior();
    virtual s32   Render();
};

typedef char daObjWlKoopaShutter_c_size_must_be_0x320[sizeof(daObjWlKoopaShutter_c) == 0x320 ? 1 : -1];

#endif
