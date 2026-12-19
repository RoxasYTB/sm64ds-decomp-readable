#ifndef DAOBJYAJIRUSI_C_H
#define DAOBJYAJIRUSI_C_H

#include "base_types.h"
#include "engine/collision/terrain_mesh_moving.h"

struct daPly_c;

#include "game/game_common.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_shadow.h"
#include "game/actor/terrain_actor.h"

struct daObjYajirusi_c : dBgActor_c {
    u8  pad_31e[0x2];
    dExtShadowModel_c mShadowModel;

    Matrix4x3 mShadowMat;
    u8 pad_378[0x4];
    u8  mVariant;

    virtual ~daObjYajirusi_c() {}

    int Behavior();
    int CleanupResources();
    int InitResources();
    int Render();

    virtual void OnAttacked1(dActor_c &other);
    virtual void OnHitByMegaChar(daPly_c &player);

    virtual void Kill();

    void UpdateShadowMatrix();
};

typedef char daObjYajirusi_c_size_must_be_0x380[sizeof(daObjYajirusi_c) == 0x380 ? 1 : -1];

#endif
