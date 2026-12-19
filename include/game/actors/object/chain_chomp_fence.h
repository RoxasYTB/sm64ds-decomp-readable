#ifndef DAOBJWANWANSHUTTER_C_H
#define DAOBJWANWANSHUTTER_C_H

#include "base_types.h"

#include "game/actor/terrain_actor.h"

struct daObjWanwanShutter_c : dBgActor_c {
    u8 mDisabled;

    virtual ~daObjWanwanShutter_c() {}

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();

    void Break();
};

typedef char
    daObjWanwanShutter_c_size_must_be_0x320[sizeof(daObjWanwanShutter_c) == 0x320 ? 1 : -1];

#endif
