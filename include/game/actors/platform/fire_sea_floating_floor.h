#ifndef DAOBJKM2_UKISHIMA_C_H
#define DAOBJKM2_UKISHIMA_C_H

#include "base_types.h"
#include "game/actors/platform/floating_floor.h"

struct daObjKm2_Ukishima_c : daObjUkiyuka_c {
    virtual ~daObjKm2_Ukishima_c()
    { }
    virtual s32 cleanup_resources();
    virtual s32 init_resources();
};

typedef char DaObjKm2UkishimaCSizeMustBe0x32c[sizeof(daObjKm2_Ukishima_c) == 0x32c ? 1 : -1];

#endif
