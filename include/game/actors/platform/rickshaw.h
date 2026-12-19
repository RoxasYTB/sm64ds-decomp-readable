#ifndef DAOBJKURUMA_C_H
#define DAOBJKURUMA_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

#ifdef __cplusplus

struct daObjKuruma_c : dBgActor_c {
    struct ResourceSet {
        SharedFileRef* model;
        SharedFileRef* collision;
        CLPSBlock* clps;
    };

    virtual ~daObjKuruma_c()
    { }

    s32 render();
    s32 behavior();

    virtual s32 init_resources() = 0;
    virtual s32 cleanup_resources() = 0;

    int cleanup_resources_from(ResourceSet*);
    int init_resources_from(ResourceSet*);
};

typedef char DaObjKurumaCSizeMustBe0x320[sizeof(daObjKuruma_c) == 0x320 ? 1 : -1];

#endif

#endif
