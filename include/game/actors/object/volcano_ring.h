#ifndef DAOBJFL_RING_C_H
#define DAOBJFL_RING_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

struct daObjFl_Ring_c : dBgActor_c {
    u8 m_state;
    u8 m_spawn_guard;
    u8 m_triggered;  

    u8 pad_321[0x1];
    u16 m_cooldown;
    u16 m_spawn_count;
    u8 pad_326[0x2];

    virtual ~daObjFl_Ring_c() {}

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 Behavior();
    virtual s32 Render();

    void on_stood_on(dActor_c *);
    static void StoodOnCallback(dBgW *, daObjFl_Ring_c *, dActor_c *);
};

typedef char DaObjFlRingCSizeMustBe0x328[sizeof(daObjFl_Ring_c) == 0x328 ? 1 : -1];

#endif
