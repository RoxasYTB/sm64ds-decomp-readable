#ifndef DAOBJRC_DORIFU_C_H
#define DAOBJRC_DORIFU_C_H

#include "base_types.h"
#include "game/actors/platform/step_staircase.h"

struct daObjRc_Dorifu_c : daObjDorifu_c {
    virtual ~daObjRc_Dorifu_c()
    { }
    int cleanup_resources();
    int init_resources();
};

typedef char DaObjRcDorifuCSizeMustBe0xdcc[sizeof(daObjRc_Dorifu_c) == 0xdcc ? 1 : -1];

#endif
