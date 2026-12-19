#ifndef DAOBJKI_HASIRA_C_H
#define DAOBJKI_HASIRA_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

struct daPly_c;

struct daObjKi_Hasira_c : dBgActor_c {
    u8 m_state;
    u8 m_turn_timer;
    s16 m_fall_speed;
    s16 m_fall_accel;
    daPly_c* m_target;

    virtual ~daObjKi_Hasira_c()
    { }

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 behavior();
    virtual s32 render();

    void update_model_matrix();
};

typedef char DaObjKiHasiraCSizeMustBe0x328[sizeof(daObjKi_Hasira_c) == 0x328 ? 1 : -1];

#endif
