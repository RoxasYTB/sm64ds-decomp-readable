#ifndef DAFEATHER_C_H
#define DAFEATHER_C_H

#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/terrain_query_actor.h"

struct daFeather_c : dActor_c {
    dExtSimpleModel_c m_model;
    dCcAc_c md_cc_ac_c;
    dBgCh_Actr m_with_mesh_clsn;
    dExtShadowModel_c m_shadow_model;

    Matrix4x3 m_shadow_mtx;
    u8 pad_36c[0xc];

    s32 m_drift_speed;
    s16 m_sway_angle;
    u8 pad_37e[0x2];

    u32 m_particle;

    u8 m_life_timer;

    virtual ~daFeather_c()
    { }

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 Behavior();
    virtual s32 Render();

    void update_model_and_shadow();
};

typedef char DaFeatherCSizeMustBe0x388[sizeof(daFeather_c) == 0x388 ? 1 : -1];

#endif
