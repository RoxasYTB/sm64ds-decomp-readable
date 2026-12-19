#ifndef DAOBJRC_KAITENDAI_C_H
#define DAOBJRC_KAITENDAI_C_H

#include "base_types.h"
#include "game/actors/platform/turntable.h"

struct daObjRc_Kaitendai_c : daObjKaitendai_c {
    virtual ~daObjRc_Kaitendai_c()
    { }
    virtual s32 cleanup_resources();
    virtual s32 init_resources();
};

typedef char DaObjRcKaitendaiCSizeMustBe0x320[sizeof(daObjRc_Kaitendai_c) == 0x320 ? 1 : -1];

#endif
