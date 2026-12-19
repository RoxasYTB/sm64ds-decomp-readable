#ifndef DAOBJBKKILLERDAI_C_H
#define DAOBJBKKILLERDAI_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

struct daPly_c;

struct daObjBkKillerdai_c : dBgActor_c {
    u32 mSpawnedUniqueID;

    virtual ~daObjBkKillerdai_c();

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void OnHitByMegaChar(daPly_c &player);

    virtual void Kill();
};

typedef char daObjBkKillerdai_c_size_must_be_0x324[sizeof(daObjBkKillerdai_c) == 0x324 ? 1 : -1];

#endif
