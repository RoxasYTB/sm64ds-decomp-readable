#ifndef DAOBJMC_METALNET_C_H
#define DAOBJMC_METALNET_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

struct daObjMc_Metalnet_c : dBgActor_c {
    virtual ~daObjMc_Metalnet_c() {}

    virtual s32   InitResources();
    virtual s32   CleanupResources();
    virtual s32   Behavior();
    virtual s32   Render();

    virtual void  OnPendingDestroy();
};

typedef char daObjMc_Metalnet_c_size_must_be_0x320[sizeof(daObjMc_Metalnet_c) == 0x320 ? 1 : -1];

#endif
