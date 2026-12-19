#ifndef DAWBM_C_H
#define DAWBM_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_simple.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"

struct daWbm_c : dEnemyBase_c {
    dCcAc_c                      md_cc_ac_c;
    dBgCh_Actr                   m_with_mesh_clsn;
    dExtSimpleModel_c m_model;
    dExtShadowModel_c                  m_shadow_model;
    Matrix4x3                    m_shadow_mat;

    Vector3 m_spawn_pos;
    s16                          m_unused_value;
    u8                           m_bounce_count;
    u8                           pad_3b7[0x1];

    s32                          m_squash_speed;
    s32                          m_squash_scale;
    s32                          m_bounce_phase;
    s32                          m_state;
    s32                          m_variant;

    virtual ~daWbm_c() {}

    int Behavior();
    int cleanup_resources();
    int init_resources();
    int Render();

    void Land();
    void burst();
    void update_model_and_shadow();
    int check_burst_hit();

    void state_drop();
    void state_fall();
    void state_bounce();
};

typedef char DaWbmCSizeMustBe0x3cc[sizeof(daWbm_c) == 0x3cc ? 1 : -1];

#endif
