#ifndef DAOBJFL_KOMAU_C_H
#define DAOBJFL_KOMAU_C_H

#include "base_types.h"

#ifdef __cplusplus

#include "game/actor/terrain_actor.h"
#include "engine/collision/hitbox_position.h"

struct daObjFl_KomaU_c : dBgActor_c {
    u8 pad_31e[2];
    u32 mParticleID[2][8];
    dCcPos_c m_colliders[8];

    virtual ~daObjFl_KomaU_c();

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 Behavior();
    virtual s32 Render();
};

typedef char DaObjFlKomaUCSizeMustBe0x540[sizeof(daObjFl_KomaU_c) == 0x540 ? 1 : -1];

#endif

#endif
