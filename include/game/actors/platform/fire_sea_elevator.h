#ifndef DAOBJKM2_AGARU_C_H
#define DAOBJKM2_AGARU_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

struct daObjKm2_Agaru_c : dBgActor_c {
    s32 m_rest_y;
    u16 m_wait_timer;
    u8 m_stood_on;
    u8 m_state;

    virtual ~daObjKm2_Agaru_c()
    { }

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 Behavior();
    virtual s32 Render();

    void on_stood_on(dActor_c*);
    static void StoodOnCallback(dBgW*, dActor_c*, dActor_c*);
};

typedef char DaObjKm2AgaruCSizeMustBe0x328[sizeof(daObjKm2_Agaru_c) == 0x328 ? 1 : -1];

#endif
