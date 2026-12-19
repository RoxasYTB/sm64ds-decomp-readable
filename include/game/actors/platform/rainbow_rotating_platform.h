#ifndef DAOBJRC_KAITENDAI_C_H
#define DAOBJRC_KAITENDAI_C_H

#include "base_types.h"
#include "game/actors/platform/turntable.h"

struct daObjRc_Kaitendai_c : daObjKaitendai_c {
    virtual ~daObjRc_Kaitendai_c() {}
    virtual s32 CleanupResources();
    virtual s32 InitResources();
};

typedef char daObjRc_Kaitendai_c_size_must_be_0x320[sizeof(daObjRc_Kaitendai_c) == 0x320 ? 1 : -1];

#endif
