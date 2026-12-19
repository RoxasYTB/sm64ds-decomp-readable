#ifndef DAOBJTTFUTA_C_H
#define DAOBJTTFUTA_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

struct daObjTtFuta_c : dBgActor_c {
    virtual ~daObjTtFuta_c();

    virtual s32   InitResources();
    virtual s32   CleanupResources();
    virtual s32   Behavior();
    virtual s32   Render();
    virtual void  OnGroundPounded(dActor_c &other);
};

typedef char daObjTtFuta_c_size_must_be_0x320[sizeof(daObjTtFuta_c) == 0x320 ? 1 : -1];

#endif
