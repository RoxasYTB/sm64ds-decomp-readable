#ifndef DAOBJRC_DORIFU_C_H
#define DAOBJRC_DORIFU_C_H

#include "base_types.h"
#include "game/actors/platform/step_staircase.h"

struct daObjRc_Dorifu_c : daObjDorifu_c {
    virtual ~daObjRc_Dorifu_c() {}
    int CleanupResources();
    int InitResources();
};

typedef char daObjRc_Dorifu_c_size_must_be_0xdcc[sizeof(daObjRc_Dorifu_c) == 0xdcc ? 1 : -1];

#endif
