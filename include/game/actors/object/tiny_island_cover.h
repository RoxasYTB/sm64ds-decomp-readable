#ifndef DAOBJTTFUTA_C_H
#define DAOBJTTFUTA_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

struct daObjTtFuta_c : dBgActor_c {
    virtual ~daObjTtFuta_c();

    virtual s32   init_resources();
    virtual s32   cleanup_resources();
    virtual s32   Behavior();
    virtual s32   Render();
    virtual void  on_ground_pounded(dActor_c &other);
};

typedef char DaObjTtFutaCSizeMustBe0x320[sizeof(daObjTtFuta_c) == 0x320 ? 1 : -1];

#endif
