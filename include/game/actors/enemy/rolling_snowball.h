#ifndef DASNOWBALL_C_H
#define DASNOWBALL_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/model/model_shadow.h"
#include "engine/model/model_texture_srt.h"
#include "engine/collision/terrain_query_actor.h"

struct daSnowball_c;

typedef int (daSnowball_c::*da_snowball_state_fn)();
struct DaSnowballStateRec {
    da_snowball_state_fn enter;
    da_snowball_state_fn update;
};

struct daSnowball_c : dEnemyBase_c {
    dCcAc_c md_cc_ac_c;
    dBgCh_Actr m_with_mesh_clsn;
    dExtSimpleModel_c m_model;
    dExtShadowModel_c m_shadow_model;
    DaSnowballStateRec *m_state_rec;

    Vector3 m_spawn_pos;

    s32 m_reached_spawn_y;

    virtual ~daSnowball_c();

    int Behavior();
    int init_resources();
    int Render();
    int cleanup_resources();
    void on_pending_destroy();

    void handle_contact();
    int State0();
    int init_state0();
    int set_state(DaSnowballStateRec *);
    void update_model_matrix();
};

typedef char DaSnowballCSizeMustBe0x38c[sizeof(daSnowball_c) == 0x38c ? 1 : -1];

#endif
