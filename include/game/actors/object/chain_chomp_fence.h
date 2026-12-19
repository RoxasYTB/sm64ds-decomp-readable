#ifndef DAOBJWANWANSHUTTER_C_H
#define DAOBJWANWANSHUTTER_C_H

#include "base_types.h"

#include "game/actor/terrain_actor.h"

struct daObjWanwanShutter_c : dBgActor_c {
    u8 m_disabled;

    virtual ~daObjWanwanShutter_c()
    { }

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 behavior();
    virtual s32 render();

    void smash_apart();
};

typedef char DaObjWanwanShutterCSizeMustBe0x320[sizeof(daObjWanwanShutter_c) == 0x320 ? 1 : -1];

#endif
