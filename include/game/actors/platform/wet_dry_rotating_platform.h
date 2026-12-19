#ifndef DAOBJWC_OBJ07_C_H
#define DAOBJWC_OBJ07_C_H

#include "base_types.h"
#include "game/actors/platform/turntable.h"

struct daObjWc_Obj07_c : daObjKaitendai_c {
    virtual ~daObjWc_Obj07_c() {}
    virtual s32 cleanup_resources();
    virtual s32 init_resources();
};

typedef char DaObjWcObj07CSizeMustBe0x320[
    sizeof(daObjWc_Obj07_c) == 0x320 ? 1 : -1];

#endif
