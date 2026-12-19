#ifndef DACHORO_ROCK_C_H
#define DACHORO_ROCK_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_simple.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/terrain_query_actor.h"

enum {
    da_choro_rock_actor_id = 0x137
};

struct daChoro_Rock_c : dEnemyBase_c {
    dExtSimpleModel_c m_model;
    dCcAc_c md_cc_ac_c;
    dBgCh_Actr m_with_mesh_clsn;
    u8 m_is_small;

    virtual ~daChoro_Rock_c();

    virtual s32 Behavior();
    virtual s32 cleanup_resources();
    virtual s32 init_resources();
    virtual s32 Render();

    void update_model_matrix();
};

typedef char DaChoroRockCSizeMustBe0x354[sizeof(daChoro_Rock_c) == 0x354 ? 1 : -1];

#endif
