#ifndef DAOBJKM1_KURUMAJIKU_C_H
#define DAOBJKM1_KURUMAJIKU_C_H

#include "base_types.h"
#include "game/actors/platform/rickshaw_axle.h"

struct daObjKm1_Kurumajiku_c : daObjKurumajiku_c {
    virtual ~daObjKm1_Kurumajiku_c()
    { }
    virtual s32 cleanup_resources();
    virtual s32 init_resources();
};

typedef char DaObjKm1KurumajikuCSizeMustBe0x330[sizeof(daObjKm1_Kurumajiku_c) == 0x330 ? 1 : -1];

#endif
