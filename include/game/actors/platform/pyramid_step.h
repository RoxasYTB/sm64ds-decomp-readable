#ifndef DAOBJDPBROCK_C_H
#define DAOBJDPBROCK_C_H

#include "base_types.h"

#ifdef __cplusplus

#include "game/actor/terrain_actor.h"
#include "engine/model/model_simple.h"

struct daObjDpBrock_c : dBgActor_c {
    u8 pad_31e[0x2];

    dExtSimpleModel_c m_step_model;
    u16 m_state_timer;
    u8 m_state;
    u8 pad_373[0x1];

    Matrix4x3 m_clsn_mat2;

    virtual ~daObjDpBrock_c()
    { }

    int behavior();
    int cleanup_resources();
    int init_resources();
    int render();

    void update_step_clsn_pos_and_rot();
    void update_step_model_pos_and_rot_y();
};

typedef char DaObjDpBrockCSizeMustBe0x3a4[sizeof(daObjDpBrock_c) == 0x3a4 ? 1 : -1];

#endif

#endif
