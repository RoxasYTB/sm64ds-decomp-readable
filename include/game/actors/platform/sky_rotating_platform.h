#ifndef DAOBJKM3_KAITENDAI_C_H
#define DAOBJKM3_KAITENDAI_C_H

#include "base_types.h"
#include "game/actors/platform/turntable.h"

struct daObjKm3_Kaitendai_c : daObjKaitendai_c {
    virtual ~daObjKm3_Kaitendai_c()
    { }
    virtual s32 cleanup_resources();
    virtual s32 init_resources();
};

typedef char DaObjKm3KaitendaiCSizeMustBe0x320[sizeof(daObjKm3_Kaitendai_c) == 0x320 ? 1 : -1];

#endif
