#ifndef DAOBJICEBLOCK_C_H
#define DAOBJICEBLOCK_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"
#include "engine/collision/hitbox_actor.h"

struct daPly_c;

struct daObjIceBlock_c : dBgActor_c {
    dCcAc_c m_collider;
    u8 m_melt_timer;
    s32 m_scale;
    u32 m_particle_handle1;
    u32 m_particle_handle2;
    dActor_c* m_contained_actor;

    virtual ~daObjIceBlock_c()
    { }

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 behavior();
    virtual s32 render();
    virtual void on_hit_by_mega_char(daPly_c& player);
    virtual void kill();

    void release_star();
};

typedef char DaObjIceBlockCSizeMustBe0x368[sizeof(daObjIceBlock_c) == 0x368 ? 1 : -1];

#endif
