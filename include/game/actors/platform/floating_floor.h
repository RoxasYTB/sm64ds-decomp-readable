#ifndef DAOBJUKIYUKA_C_H
#define DAOBJUKIYUKA_C_H

#include "base_types.h"

#include "game/actor/terrain_actor.h"

struct daObjUkiyuka_c : dBgActor_c {
    struct Resources {
        SharedFilePtr *model;
        SharedFilePtr *collision;
        CLPS_Block *clps;
    };

    s32 mRestY;
    fx32 mBobAmplitude;
    u16 mBobPhase;
    u16 mRestTimer;

    virtual ~daObjUkiyuka_c() {}

    s32 Behavior();
    s32 Render();

    virtual s32 InitResources() = 0;
    virtual s32 CleanupResources() = 0;

    int CleanupResourcesFrom(Resources *);
    int InitResourcesFrom(Resources *, int);
};

typedef char daObjUkiyuka_c_size_must_be_0x32c[sizeof(daObjUkiyuka_c) == 0x32c ? 1 : -1];

#endif
