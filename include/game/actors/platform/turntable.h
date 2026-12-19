#ifndef DAOBJKAITENDAI_C_H
#define DAOBJKAITENDAI_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

struct ResourceDescriptor;

#ifdef __cplusplus

struct daObjKaitendai_c : dBgActor_c {
    virtual ~daObjKaitendai_c() {}

    s32 Behavior();
    s32 Render();

    int InitResourcesFrom(ResourceDescriptor *, s16);
    int CleanupResourcesFrom(ResourceDescriptor *);

    virtual s32 InitResources() = 0;
    virtual s32 CleanupResources() = 0;
};

typedef char daObjKaitendai_c_size_must_be_0x320[sizeof(daObjKaitendai_c) == 0x320 ? 1 : -1];

#endif

#endif
