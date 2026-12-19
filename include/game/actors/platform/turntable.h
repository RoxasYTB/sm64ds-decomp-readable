#ifndef DAOBJKAITENDAI_C_H
#define DAOBJKAITENDAI_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

struct ResourceDescriptor;

#ifdef __cplusplus

struct daObjKaitendai_c : dBgActor_c {
    virtual ~daObjKaitendai_c()
    { }

    s32 behavior();
    s32 render();

    int init_resources_from(ResourceDescriptor*, s16);
    int cleanup_resources_from(ResourceDescriptor*);

    virtual s32 init_resources() = 0;
    virtual s32 cleanup_resources() = 0;
};

typedef char DaObjKaitendaiCSizeMustBe0x320[sizeof(daObjKaitendai_c) == 0x320 ? 1 : -1];

#endif

#endif
