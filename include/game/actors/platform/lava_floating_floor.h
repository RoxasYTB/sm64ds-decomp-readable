#ifndef DAOBJFL_UKIYUKA_C_H
#define DAOBJFL_UKIYUKA_C_H

#include "base_types.h"

#ifdef __cplusplus

#include "game/actors/platform/floating_floor.h"

struct daObjFl_Ukiyuka_c : daObjUkiyuka_c {
    u8 mVariant;
    virtual ~daObjFl_Ukiyuka_c();

    int CleanupResources();
    int InitResources();
};

typedef char daObjFl_Ukiyuka_c_size_must_be_0x330[sizeof(daObjFl_Ukiyuka_c) == 0x330 ? 1 : -1];

#endif

#endif
