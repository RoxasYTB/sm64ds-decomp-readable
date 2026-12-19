#ifndef DAOBJLAVA_C_H
#define DAOBJLAVA_C_H

#include "types.h"
#include "dActor_c.h"

struct daObjLava_c : dActor_c {
    u32 mEffectHandle;

    virtual ~daObjLava_c() {}
    virtual s32 InitResources();
    virtual s32 Behavior();
};

typedef char daObjLava_c_size_must_be_0xd8[sizeof(daObjLava_c) == 0xd8 ? 1 : -1];

#endif
