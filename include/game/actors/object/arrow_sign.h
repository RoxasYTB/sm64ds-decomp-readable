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
    u8 pad_31e[0x2];
    dExtShadowModel_c m_shadow_model;

    Matrix4x3 m_shadow_mat;
    u8 pad_378[0x4];
    u8 m_variant;

    virtual ~daObjYajirusi_c()
    { }

    int behavior();
    int cleanup_resources();
    int init_resources();
    int render();

    virtual void on_attacked1(dActor_c& other);
    virtual void on_hit_by_mega_char(daPly_c& player);

    virtual void kill();

    void update_shadow_matrix();
};

typedef char DaObjYajirusiCSizeMustBe0x380[sizeof(daObjYajirusi_c) == 0x380 ? 1 : -1];

#endif
