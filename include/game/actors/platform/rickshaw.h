#ifndef DAOBJKURUMA_C_H
#define DAOBJKURUMA_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

#ifdef __cplusplus

struct daObjKuruma_c : dBgActor_c {
    struct Resources {
        SharedFilePtr* model;
        SharedFilePtr* collision;
        CLPSBlock* clps;
    };

    virtual ~daObjKuruma_c()
    { }

    s32 Render();
    s32 Behavior();

    virtual s32 init_resources() = 0;
    virtual s32 cleanup_resources() = 0;

    int cleanup_resources_from(Resources*);
    int init_resources_from(Resources*);
};

typedef char DaObjKurumaCSizeMustBe0x320[sizeof(daObjKuruma_c) == 0x320 ? 1 : -1];

#endif

#endif
