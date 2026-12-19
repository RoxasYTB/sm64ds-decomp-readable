#ifndef DAOBJKM3_KURUMAJIKU_C_H
#define DAOBJKM3_KURUMAJIKU_C_H

#include "base_types.h"
#include "game/actors/platform/rickshaw_axle.h"

struct daObjKm3_Kurumajiku_c : daObjKurumajiku_c {
    virtual ~daObjKm3_Kurumajiku_c() {}
    int CleanupResources();
    int InitResources();
};

typedef char
    daObjKm3_Kurumajiku_c_size_must_be_0x330[sizeof(daObjKm3_Kurumajiku_c) == 0x330 ? 1 : -1];

#endif
