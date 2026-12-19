#ifndef DAOBJWC_OBJ04_C_H
#define DAOBJWC_OBJ04_C_H

#include "base_types.h"

#ifdef __cplusplus

#include "game/actor/terrain_actor.h"

struct daObjWc_Obj04_c : dBgActor_c {
    dExtSimpleModel_c m_model2;
    Matrix4x3 m_clsn_mat2;
    u16 m_state_timer;
    u8 m_state;
    u8 m_visible;
    u8 mEventID;

    int init_resources();
    int cleanup_resources();
    int Behavior();
    int Render();

    void update_clsn_matrix();
    void update_model_matrix();

    virtual ~daObjWc_Obj04_c()
    { }
};

typedef char DaObjWcObj04CSizeMustBe0x3a8[sizeof(daObjWc_Obj04_c) == 0x3a8 ? 1 : -1];

#endif

#endif
