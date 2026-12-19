#ifndef DAOBJKM1_KURUMAJIKU_C_H
#define DAOBJKM1_KURUMAJIKU_C_H

#include "base_types.h"
#include "game/actors/platform/rickshaw_axle.h"

struct daObjKm1_Kurumajiku_c : daObjKurumajiku_c {
    virtual ~daObjKm1_Kurumajiku_c() {}
    virtual s32 CleanupResources();
    virtual s32 InitResources();
};

typedef char
    daObjKm1_Kurumajiku_c_size_must_be_0x330[sizeof(daObjKm1_Kurumajiku_c) == 0x330 ? 1 : -1];

#endif
