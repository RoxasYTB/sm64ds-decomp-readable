#ifndef DAOBJKURUMA_C_H
#define DAOBJKURUMA_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

#ifdef __cplusplus

struct daObjKuruma_c : dBgActor_c {
    struct Resources {
        SharedFilePtr *model;
        SharedFilePtr *collision;
        CLPS_Block *clps;
    };

    virtual ~daObjKuruma_c() {}

    s32 Render();
    s32 Behavior();

    virtual s32 InitResources() = 0;
    virtual s32 CleanupResources() = 0;

    int CleanupResourcesFrom(Resources *);
    int InitResourcesFrom(Resources *);
};

typedef char daObjKuruma_c_size_must_be_0x320[sizeof(daObjKuruma_c) == 0x320 ? 1 : -1];

#endif

#endif
