#ifndef DAOBJKURUMAJIKU_C_H
#define DAOBJKURUMAJIKU_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

#ifdef __cplusplus

struct daObjKurumajiku_c : dBgActor_c {
    struct Resources {
        SharedFilePtr *model;
        SharedFilePtr *collision;
        CLPS_Block *clps;
    };

    u32 mMountedActorIds[4];

    virtual ~daObjKurumajiku_c() {}

    s32 Behavior();
    s32 Render();

    virtual s32 InitResources() = 0;
    virtual s32 CleanupResources() = 0;

    int UpdateModelTransform();
    int CleanupResourcesFrom(Resources *);
    int InitResourcesFrom(Resources *, unsigned int);
};

typedef char daObjKurumajiku_c_size_must_be_0x330[sizeof(daObjKurumajiku_c) == 0x330 ? 1 : -1];

#endif

#endif
