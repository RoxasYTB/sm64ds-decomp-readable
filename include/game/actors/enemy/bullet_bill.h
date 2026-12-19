#ifndef DAKLR_C_H
#define DAKLR_C_H

#include "base_types.h"
#include "game/actor/enemy.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/collision/hitbox_actor_position.h"

struct daKlr_c : dEnemyBase_c {
    dCcAcPos_c m_cyl_clsn;
    dBgCh_Actr m_wall_clsn;
    dExtSimpleModel_c m_model;
    dExtSimpleModel_c m_model2;
    dExtShadowModel_c m_shadow;
    s32 m_state;
    u32 m_smoke_trail_id;

    dActor_c* m_launcher;

    virtual ~daKlr_c()
    { }

    virtual int on_aimed_at_with_egg();

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 behavior();
    virtual s32 render();

    void state_fly();
    void state_shot_down();

    void update_model_and_shadow();
};

typedef char DaKlrCSizeMustBe0x3e0[sizeof(daKlr_c) == 0x3e0 ? 1 : -1];

#endif
