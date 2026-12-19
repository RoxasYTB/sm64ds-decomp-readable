#ifndef DAOBJKM2_NOBIRU_C_H
#define DAOBJKM2_NOBIRU_C_H

#include "game/actor/game_actor.h"
#include "engine/model/model_simple.h"
#include "engine/collision/terrain_mesh_moving_scaled.h"

struct daObjKm2_Nobiru_c : dActor_c {
    u8 m_growing;
    u8 m_pad0_d5[0x3];
    dExtSimpleModel_c m_model;
    Matrix4x3 m_collider_transform;
    dBgW_KcMbgSclY m_collider;

    virtual ~daObjKm2_Nobiru_c();

    virtual int init_resources();
    virtual int cleanup_resources();
    virtual int Behavior();
    virtual int Render();
    virtual void on_pending_destroy();

    void update_collider_transform();
    void update_model_transform();
};

typedef char DaObjKm2NobiruCSizeMustBe0x328[sizeof(daObjKm2_Nobiru_c) == 0x328 ? 1 : -1];

#endif
