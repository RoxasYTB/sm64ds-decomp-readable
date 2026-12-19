#ifndef DAOBJKM3_DORIFU_C_H
#define DAOBJKM3_DORIFU_C_H

#include "base_types.h"
#include "game/actors/platform/step_staircase.h"

struct daObjKm3_Dorifu_c : daObjDorifu_c {
    virtual ~daObjKm3_Dorifu_c()
    { }
    int cleanup_resources();
    int init_resources();
};

typedef char DaObjKm3DorifuCSizeMustBe0xdcc[sizeof(daObjKm3_Dorifu_c) == 0xdcc ? 1 : -1];

#endif
