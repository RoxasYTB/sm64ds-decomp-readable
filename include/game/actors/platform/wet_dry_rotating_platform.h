#ifndef DAOBJWC_OBJ07_C_H
#define DAOBJWC_OBJ07_C_H

#include "base_types.h"
#include "game/actors/platform/turntable.h"

struct daObjWc_Obj07_c : daObjKaitendai_c {
    virtual ~daObjWc_Obj07_c() {}
    virtual s32 CleanupResources();
    virtual s32 InitResources();
};

typedef char daObjWc_Obj07_c_size_must_be_0x320[
    sizeof(daObjWc_Obj07_c) == 0x320 ? 1 : -1];

#endif
