#ifndef DAOBJKM2_GURA_C_H
#define DAOBJKM2_GURA_C_H

#include "base_types.h"
#include "game/actors/platform/wobbling_platform.h"

struct daObjKm2_Gura_c : daObjGuragura_c {
    virtual ~daObjKm2_Gura_c() {}
    s32 CleanupResources();
    s32 InitResources();
};

typedef char daObjKm2_Gura_c_size_must_be_0x350[
    sizeof(daObjKm2_Gura_c) == 0x350 ? 1 : -1];

#endif
