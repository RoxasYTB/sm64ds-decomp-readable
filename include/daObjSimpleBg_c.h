#ifndef DAOBJSIMPLEBG_C_H
#define DAOBJSIMPLEBG_C_H

#include "types.h"
#include "dBgActor_c.h"

struct daObjSimpleBg_c : dBgActor_c {
    u8 mVariant;

    virtual ~daObjSimpleBg_c();

    int Behavior();
    int CleanupResources();
    int InitResources();
    int Render();
};

typedef char daObjSimpleBg_c_size_must_be_0x320[sizeof(daObjSimpleBg_c) == 0x320 ? 1 : -1];

#endif
