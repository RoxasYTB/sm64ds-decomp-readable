#ifndef DAOBJKM2_UKISHIMA_C_H
#define DAOBJKM2_UKISHIMA_C_H

#include "base_types.h"
#include "game/actors/platform/floating_floor.h"

struct daObjKm2_Ukishima_c : daObjUkiyuka_c {
    virtual ~daObjKm2_Ukishima_c() {}
    virtual s32 CleanupResources();
    virtual s32 InitResources();
};

typedef char daObjKm2_Ukishima_c_size_must_be_0x32c[sizeof(daObjKm2_Ukishima_c) == 0x32c ? 1 : -1];

#endif
