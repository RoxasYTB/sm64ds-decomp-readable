#ifndef DAOBJCTMECHA09_C_H
#define DAOBJCTMECHA09_C_H

#include "base_types.h"
#include "engine/math/matrix_types.h"

#ifdef __cplusplus

#include "game/actor/terrain_actor.h"
#include "engine/model/model_shadow.h"

struct daObjCtMecha09_c : dBgActor_c {
    u8 pad_31e[0x2];
    s32 m_start_pos_y;
    s32 m_end_pos_y;
    s8 m_direction;
    u8 pad_329[0x1];
    u16 m_leg_timer;
    u16 m_leg_length;
    u8 pad_32e[0x2];
    s32 m_ground_y;
    dExtShadowModel_c m_shadow_model;

    virtual ~daObjCtMecha09_c();

    int Behavior();
    int cleanup_resources();
    int init_resources();
    int Render();

    void update_shadow();

    Matrix4x3 m_shadow_mat;
};

typedef char DaObjCtMecha09CSizeMustBe0x38c[sizeof(daObjCtMecha09_c) == 0x38c ? 1 : -1];

#endif

#endif
