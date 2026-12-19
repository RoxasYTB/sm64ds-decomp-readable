#ifndef DAOBJKM3_KAITENDAI_C_H
#define DAOBJKM3_KAITENDAI_C_H

#include "types.h"
#include "daObjKaitendai_c.h"

struct daObjKm3_Kaitendai_c : daObjKaitendai_c {
    virtual ~daObjKm3_Kaitendai_c() {}
    virtual s32 CleanupResources();
    virtual s32 InitResources();
};

typedef char
    daObjKm3_Kaitendai_c_size_must_be_0x320[sizeof(daObjKm3_Kaitendai_c) == 0x320 ? 1 : -1];

#endif
