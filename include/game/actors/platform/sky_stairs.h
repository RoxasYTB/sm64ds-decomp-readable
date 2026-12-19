#ifndef DAOBJKM3_DORIFU_C_H
#define DAOBJKM3_DORIFU_C_H

#include "base_types.h"
#include "game/actors/platform/step_staircase.h"

struct daObjKm3_Dorifu_c : daObjDorifu_c {
    virtual ~daObjKm3_Dorifu_c() {}
    int CleanupResources();
    int InitResources();
};

typedef char daObjKm3_Dorifu_c_size_must_be_0xdcc[sizeof(daObjKm3_Dorifu_c) == 0xdcc ? 1 : -1];

#endif
