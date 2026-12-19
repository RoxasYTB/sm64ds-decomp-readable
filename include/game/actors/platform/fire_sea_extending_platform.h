#ifndef DAOBJKM2_NOBIRU_C_H
#define DAOBJKM2_NOBIRU_C_H

#include "game/actor/game_actor.h"
#include "engine/model/model_simple.h"
#include "engine/collision/terrain_mesh_moving_scaled.h"

struct daObjKm2_Nobiru_c : dActor_c {
    u8 mGrowing;
    u8 mPad0d5[0x3];
    dExtSimpleModel_c mModel;
    Matrix4x3 mColliderTransform;
    dBgW_KcMbgSclY mCollider;

    virtual ~daObjKm2_Nobiru_c();

    virtual int InitResources();
    virtual int CleanupResources();
    virtual int Behavior();
    virtual int Render();
    virtual void OnPendingDestroy();

    void UpdateColliderTransform();
    void UpdateModelTransform();
};

typedef char daObjKm2_Nobiru_c_size_must_be_0x328[sizeof(daObjKm2_Nobiru_c) == 0x328 ? 1 : -1];

#endif
