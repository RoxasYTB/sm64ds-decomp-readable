#ifndef DAOBJTDFUTA_C_H
#define DAOBJTDFUTA_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

struct daObjTdFuta_c : dBgActor_c {
    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();

    virtual ~daObjTdFuta_c() {}
};

typedef char daObjTdFuta_c_size_must_be_0x320[sizeof(daObjTdFuta_c) == 0x320 ? 1 : -1];

#endif
