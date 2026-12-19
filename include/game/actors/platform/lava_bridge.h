#ifndef DAOBJFL_LONDON_C_H
#define DAOBJFL_LONDON_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

struct daObjFl_London_c : dBgActor_c {
    virtual ~daObjFl_London_c()
    { }

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 behavior();
    virtual s32 render();

    void update_model_matrix();

    u8 m_cooldown;
    u8 m_flag;
};

typedef char DaObjFlLondonCSizeMustBe0x320[sizeof(daObjFl_London_c) == 0x320 ? 1 : -1];

#endif
