#ifndef DAOBJUKIYUKA_C_H
#define DAOBJUKIYUKA_C_H

#include "base_types.h"

#include "game/actor/terrain_actor.h"

struct daObjUkiyuka_c : dBgActor_c {
    struct ResourceSet {
        SharedFileRef* model;
        SharedFileRef* collision;
        CLPSBlock* clps;
    };

    s32 m_rest_y;
    fx32 m_bob_amplitude;
    u16 m_bob_phase;
    u16 m_rest_timer;

    virtual ~daObjUkiyuka_c()
    { }

    s32 behavior();
    s32 render();

    virtual s32 init_resources() = 0;
    virtual s32 cleanup_resources() = 0;

    int cleanup_resources_from(ResourceSet*);
    int init_resources_from(ResourceSet*, int);
};

typedef char DaObjUkiyukaCSizeMustBe0x32c[sizeof(daObjUkiyuka_c) == 0x32c ? 1 : -1];

#endif
