#ifndef DAOBJKM1_KURUMA_C_H
#define DAOBJKM1_KURUMA_C_H

#include "base_types.h"
#include "game/actors/platform/rickshaw.h"

struct daObjKm1_Kuruma_c : daObjKuruma_c {
    virtual ~daObjKm1_Kuruma_c() {}
    int CleanupResources();
    int InitResources();
};

typedef char daObjKm1_Kuruma_c_size_must_be_0x320[sizeof(daObjKm1_Kuruma_c) == 0x320 ? 1 : -1];

#endif
