#ifndef DAOBJBK_UKISIMA_C_H
#define DAOBJBK_UKISIMA_C_H

#include "base_types.h"
#include "game/actors/platform/turntable.h"

struct daObjBk_Ukisima_c : daObjKaitendai_c {
    virtual ~daObjBk_Ukisima_c() {}
    virtual s32 CleanupResources();
    virtual s32 InitResources();
};

typedef char daObjBk_Ukisima_c_size_must_be_0x320[sizeof(daObjBk_Ukisima_c) == 0x320 ? 1 : -1];

#endif
