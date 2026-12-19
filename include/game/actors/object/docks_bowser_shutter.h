#ifndef DAOBJWLKOOPASHUTTER_C_H
#define DAOBJWLKOOPASHUTTER_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

struct daObjWlKoopaShutter_c : dBgActor_c {
    virtual ~daObjWlKoopaShutter_c();

    virtual s32   init_resources();
    virtual s32   cleanup_resources();
    virtual s32   Behavior();
    virtual s32   Render();
};

typedef char DaObjWlKoopaShutterCSizeMustBe0x320[sizeof(daObjWlKoopaShutter_c) == 0x320 ? 1 : -1];

#endif
