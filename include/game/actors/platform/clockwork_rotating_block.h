#ifndef DAOBJCTROTATEBLOCK_C_H
#define DAOBJCTROTATEBLOCK_C_H

#include "game/actor/terrain_actor.h"
#include "engine/model/model_shadow.h"

struct daObjCtRotateBlock_c : dBgActor_c {
    dExtSimpleModel_c m_rotating_model;
    s32 m_offset_y;
    u16 m_wait_timer;
    u8 m_state;
    u8 m_variant;
    s16 m_target_angle_z;
    u8 m_uneven_ground;
    u8 m_pad37_b;
    s32 m_floor_y;
    dExtShadowModel_c m_shadow_model;
    Matrix4x3 m_shadow_mat;

    virtual ~daObjCtRotateBlock_c();

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 Behavior();
    virtual s32 Render();

    void update_shadow();
    void update_clsn();
    void update_model();
};

typedef char
    DaObjCtRotateBlockCSizeMustBe0x3d8[sizeof(daObjCtRotateBlock_c) == 0x3d8 ? 1 : -1];

#endif
