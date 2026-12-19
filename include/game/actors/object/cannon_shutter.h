#ifndef DAOBJCANNONSHUTTER_C_H
#define DAOBJCANNONSHUTTER_C_H

#include "base_types.h"

#ifdef __cplusplus

#include "game/actor/terrain_actor.h"

struct daObjCannonShutter_c : dBgActor_c {
    u8 pad_31e[0x2];
    Vector3 m_home_pos;
    u8 m_opening;
    u8 m_open_phase;
    u8 m_cannon_open;

    virtual ~daObjCannonShutter_c()
    { }

    int behavior();
    int cleanup_resources();
    int init_resources();
    int render();
    void start_opening();
};

typedef char DaObjCannonShutterCSizeMustBe0x330[sizeof(daObjCannonShutter_c) == 0x330 ? 1 : -1];

#endif

#endif
