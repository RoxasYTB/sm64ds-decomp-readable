#ifndef DAOBJFL_BLOCK_C_H
#define DAOBJFL_BLOCK_C_H

#include "base_types.h"

#include "game/actor/terrain_actor.h"

struct daObjFl_Block_c : dBgActor_c {
    u8 pad_31e[0x2];
    s32 m_max_pos_y;
    u8 m_had_clsn;  

    virtual ~daObjFl_Block_c() {}

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 Behavior();
    virtual s32 Render();

    void on_stood_on(dActor_c *);
    static void StoodOnCallback(dBgW *, dActor_c *, dActor_c *);
};

typedef char DaObjFlBlockCSizeMustBe0x328[sizeof(daObjFl_Block_c) == 0x328 ? 1 : -1];

#endif
