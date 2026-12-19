#ifndef DAOBJRC_GURUGURU_C_H
#define DAOBJRC_GURUGURU_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

struct daObjRc_Guruguru_c : dBgActor_c {
    s16 m_ang_vel_y;

    virtual ~daObjRc_Guruguru_c()
    { }

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 Behavior();
    virtual s32 Render();
};

typedef char DaObjRcGuruguruCSizeMustBe0x320[sizeof(daObjRc_Guruguru_c) == 0x320 ? 1 : -1];

#endif
