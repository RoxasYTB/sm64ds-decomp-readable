#ifndef DAOBJKURUMAJIKU_C_H
#define DAOBJKURUMAJIKU_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

#ifdef __cplusplus

struct daObjKurumajiku_c : dBgActor_c {
    struct ResourceSet {
        SharedFileRef* model;
        SharedFileRef* collision;
        CLPSBlock* clps;
    };

    u32 m_mounted_actor_ids[4];

    virtual ~daObjKurumajiku_c()
    { }

    s32 behavior();
    s32 render();

    virtual s32 init_resources() = 0;
    virtual s32 cleanup_resources() = 0;

    int update_model_transform();
    int cleanup_resources_from(ResourceSet*);
    int init_resources_from(ResourceSet*, unsigned int);
};

typedef char DaObjKurumajikuCSizeMustBe0x330[sizeof(daObjKurumajiku_c) == 0x330 ? 1 : -1];

#endif

#endif
