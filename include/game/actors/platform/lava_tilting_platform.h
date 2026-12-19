#ifndef DAOBJFL_GURA_C_H
#define DAOBJFL_GURA_C_H

#include "base_types.h"
#include "game/actors/platform/wobbling_platform.h"

struct daObjFl_Gura_c : daObjGuragura_c {
    virtual ~daObjFl_Gura_c() {}
    virtual s32 CleanupResources();
    virtual s32 InitResources();
};

typedef char daObjFl_Gura_c_size_must_be_0x350[
    sizeof(daObjFl_Gura_c) == 0x350 ? 1 : -1];

#endif
