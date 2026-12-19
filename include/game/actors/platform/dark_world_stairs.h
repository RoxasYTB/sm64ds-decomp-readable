#ifndef DAOBJKM1_DORIFU_C_H
#define DAOBJKM1_DORIFU_C_H

#include "base_types.h"
#include "game/actors/platform/step_staircase.h"

struct daObjKm1_Dorifu_c : daObjDorifu_c {
    virtual ~daObjKm1_Dorifu_c() {}
    s32 CleanupResources();
    s32 InitResources();
};

typedef char daObjKm1_Dorifu_c_size_must_be_0xdcc[sizeof(daObjKm1_Dorifu_c) == 0xdcc ? 1 : -1];

#endif
