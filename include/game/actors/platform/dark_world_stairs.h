#ifndef DAOBJKM1_DORIFU_C_H
#define DAOBJKM1_DORIFU_C_H

#include "base_types.h"
#include "game/actors/platform/step_staircase.h"

struct daObjKm1_Dorifu_c : daObjDorifu_c {
    virtual ~daObjKm1_Dorifu_c()
    { }
    s32 cleanup_resources();
    s32 init_resources();
};

typedef char DaObjKm1DorifuCSizeMustBe0xdcc[sizeof(daObjKm1_Dorifu_c) == 0xdcc ? 1 : -1];

#endif
