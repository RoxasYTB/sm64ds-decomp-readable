#ifndef DAOBJFL_KOMAU_C_H
#define DAOBJFL_KOMAU_C_H

#include "types.h"

#ifdef __cplusplus

#include "dBgActor_c.h"
#include "dCcPos_c.h"

struct daObjFl_KomaU_c : dBgActor_c {
    u8 pad_31e[2];
    u32 mParticleID[2][8];
    dCcPos_c mColliders[8];

    virtual ~daObjFl_KomaU_c();

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();
};

typedef char daObjFl_KomaU_c_size_must_be_0x540[sizeof(daObjFl_KomaU_c) == 0x540 ? 1 : -1];

#endif

#endif
