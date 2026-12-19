#ifndef DAOBJTDFUTA_C_H
#define DAOBJTDFUTA_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

struct daObjTdFuta_c : dBgActor_c {
    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 Behavior();
    virtual s32 Render();

    virtual ~daObjTdFuta_c()
    { }
};

typedef char DaObjTdFutaCSizeMustBe0x320[sizeof(daObjTdFuta_c) == 0x320 ? 1 : -1];

#endif
