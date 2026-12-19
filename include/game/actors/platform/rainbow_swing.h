#ifndef DAOBJRCBURANKO_C_H
#define DAOBJRCBURANKO_C_H

#include "base_types.h"

#ifdef __cplusplus

#include "game/actor/terrain_actor.h"

struct daObjRcBuranko_c : dBgActor_c {
    s16 m_swing_vel_z;

    virtual ~daObjRcBuranko_c()
    { }

    int init_resources();
    int behavior();
    int render();
    int cleanup_resources();

    void update_model_matrix();
};

typedef char DaObjRcBurankoCSizeMustBe0x320[sizeof(daObjRcBuranko_c) == 0x320 ? 1 : -1];

#endif

#endif
