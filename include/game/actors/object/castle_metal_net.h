#ifndef DAOBJMC_METALNET_C_H
#define DAOBJMC_METALNET_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

struct daObjMc_Metalnet_c : dBgActor_c {
    virtual ~daObjMc_Metalnet_c() {}

    virtual s32   init_resources();
    virtual s32   cleanup_resources();
    virtual s32   Behavior();
    virtual s32   Render();

    virtual void  on_pending_destroy();
};

typedef char DaObjMcMetalnetCSizeMustBe0x320[sizeof(daObjMc_Metalnet_c) == 0x320 ? 1 : -1];

#endif
