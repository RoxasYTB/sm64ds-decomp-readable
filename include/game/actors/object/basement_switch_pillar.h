#ifndef DAOBJC0_SWITCH_C_H
#define DAOBJC0_SWITCH_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

struct daObjC0_Switch_c : dBgActor_c {
    u8  mPressed;

    virtual s32   InitResources();
    virtual s32   CleanupResources();
    virtual s32   Behavior();
    virtual s32   Render();
    virtual void  OnGroundPounded(dActor_c &other);

    virtual ~daObjC0_Switch_c() {}
};

typedef char daObjC0_Switch_c_size_must_be_0x320[sizeof(daObjC0_Switch_c) == 0x320 ? 1 : -1];

#endif
