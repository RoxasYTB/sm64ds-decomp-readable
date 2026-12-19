#ifndef DAOBJFL_KOMA_D_C_H
#define DAOBJFL_KOMA_D_C_H

#include "base_types.h"

#ifdef __cplusplus

#include "game/actors/platform/turntable.h"

struct daObjFl_Koma_D_c : daObjKaitendai_c {
    virtual ~daObjFl_Koma_D_c();

    virtual int CleanupResources();
    virtual int InitResources();
};

typedef char daObjFl_Koma_D_c_size_must_be_0x320[sizeof(daObjFl_Koma_D_c) == 0x320 ? 1 : -1];

#endif

#endif
