#ifndef DAOBJSWDOOR_C_H
#define DAOBJSWDOOR_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

#ifdef __cplusplus

struct ResourceDescriptor;

struct daObjSwdoor_c : dBgActor_c {
    virtual ~daObjSwdoor_c()
    { }

    s32 Render();

    virtual s32 init_resources() = 0;
    virtual s32 cleanup_resources() = 0;
    virtual s32 Behavior() = 0;

    s32 init_resources_from(ResourceDescriptor*);
    s32 cleanup_resources_from(ResourceDescriptor*);
    s32 update_shutter();

    u8 m_turn_dir;
    u8 m_state;
    u8 m_timer;
    u8 m_event_bit;
};

typedef char DaObjSwdoorCSizeMustBe0x324[sizeof(daObjSwdoor_c) == 0x324 ? 1 : -1];

#endif

#endif
