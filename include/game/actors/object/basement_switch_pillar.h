#ifndef DAOBJC0_SWITCH_C_H
#define DAOBJC0_SWITCH_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

struct daObjC0_Switch_c : dBgActor_c {
    u8  m_pressed;

    virtual s32   init_resources();
    virtual s32   cleanup_resources();
    virtual s32   Behavior();
    virtual s32   Render();
    virtual void  on_ground_pounded(dActor_c &other);

    virtual ~daObjC0_Switch_c() {}
};

typedef char DaObjC0SwitchCSizeMustBe0x320[sizeof(daObjC0_Switch_c) == 0x320 ? 1 : -1];

#endif
