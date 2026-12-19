#ifndef DAOBJFL_SEESAW_C_H
#define DAOBJFL_SEESAW_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

struct daObjFl_Seesaw_c : dBgActor_c {
    s16 m_swing_step;
    u8 m_swing_cooldown;
    u8 pad_321[0x3];

    virtual ~daObjFl_Seesaw_c();

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 Behavior();
    virtual s32 Render();

    void update_model_transform();
};

typedef char DaObjFlSeesawCSizeMustBe0x324[sizeof(daObjFl_Seesaw_c) == 0x324 ? 1 : -1];

#endif
