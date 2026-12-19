#ifndef DAOBJRCBURANKO_C_H
#define DAOBJRCBURANKO_C_H

#include "base_types.h"

#ifdef __cplusplus

#include "game/actor/terrain_actor.h"

struct daObjRcBuranko_c : dBgActor_c {
    s16 mSwingVelZ; 

    virtual ~daObjRcBuranko_c() {}

    int InitResources();
    int Behavior();
    int Render();
    int CleanupResources();

    void UpdateModelMatrix();
};

typedef char daObjRcBuranko_c_size_must_be_0x320[sizeof(daObjRcBuranko_c) == 0x320 ? 1 : -1];

#endif

#endif
