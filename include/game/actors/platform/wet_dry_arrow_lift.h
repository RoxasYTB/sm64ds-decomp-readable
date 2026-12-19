#ifndef DAOBJWC_OBJ02_C_H
#define DAOBJWC_OBJ02_C_H
#include "base_types.h"

#ifdef __cplusplus

#include "game/actor/terrain_actor.h"

struct daObjWc_Obj02_c : dBgActor_c {
    s32 m_travel_dist;
    u16 m_state_timer;
    u8 m_triggered;
    u8 m_state;

    virtual ~daObjWc_Obj02_c()
    { }

    int init_resources();
    int cleanup_resources();
    int Behavior();
    int Render();

    void on_stood_on(dActor_c*);
    static void StoodOnCallback(void*, daObjWc_Obj02_c*, dActor_c*);
};

typedef char DaObjWcObj02CSizeMustBe0x328[sizeof(daObjWc_Obj02_c) == 0x328 ? 1 : -1];

#endif

#endif
