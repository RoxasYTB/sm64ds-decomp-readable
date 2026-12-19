#ifndef DAOBJSWDOOR_C_H
#define DAOBJSWDOOR_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

#ifdef __cplusplus

struct ResourceDescriptor;

struct daObjSwdoor_c : dBgActor_c {
    virtual ~daObjSwdoor_c() {}

    s32 Render();

    virtual s32 InitResources() = 0;
    virtual s32 CleanupResources() = 0;
    virtual s32 Behavior() = 0;

    s32 InitResourcesFrom(ResourceDescriptor *);
    s32 CleanupResourcesFrom(ResourceDescriptor *);
    s32 UpdateShutter();

    u8 mTurnDir;
    u8 mState;
    u8 mTimer;
    u8 mEventBit;
};

typedef char daObjSwdoor_c_size_must_be_0x324[sizeof(daObjSwdoor_c) == 0x324 ? 1 : -1];

#endif

#endif
