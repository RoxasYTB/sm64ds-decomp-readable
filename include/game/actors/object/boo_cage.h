#ifndef DATBASKET_C_H
#define DATBASKET_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_simple.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"

struct daTBasket_c : dEnemyBase_c {
    dCcAc_c           md_cc_ac_c;
    dBgCh_Actr                 m_with_mesh_clsn;
    dExtSimpleModel_c m_model;
    dExtShadowModel_c                  m_shadow_model;
    s32                          mParticleID;
    u16 m_sound_timer;
    u8                           m_mute_secret_sound;
    u8  pad_37f[0x1];

    virtual ~daTBasket_c();
    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 Behavior();
    virtual s32 Render();

    void update_basket_shadow();
};

typedef char DaTBasketCSizeMustBe0x380[sizeof(daTBasket_c) == 0x380 ? 1 : -1];

#endif
