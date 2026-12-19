#ifndef DAOBJFL_UKIKI_C_H
#define DAOBJFL_UKIKI_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

#ifdef __cplusplus

struct daObjFl_UkiKi_c : dBgActor_c {
    u8 pad_31e[0x2];

    s32 m_original_pos_y;

    s16 m_phase_angle;

    virtual ~daObjFl_UkiKi_c()
    { }

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 Behavior();
    virtual s32 Render();
};

typedef char DaObjFlUkiKiCSizeMustBe0x328[sizeof(daObjFl_UkiKi_c) == 0x328 ? 1 : -1];

#endif

#endif
