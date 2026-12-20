#ifndef DAPROPELLER_HEYHO_FIRE_C_H
#define DAPROPELLER_HEYHO_FIRE_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/model/model_shadow.h"
#include "engine/model/model_texture_srt.h"
#include "engine/collision/terrain_query_actor.h"

struct daPropeller_Heyho_Fire_c : dEnemyBase_c {
    struct MachineState {
        int (daPropeller_Heyho_Fire_c::*m_init)();
        int (daPropeller_Heyho_Fire_c::*m_main)();
    };

    dCcAc_c md_cc_ac_c;
    dBgCh_Actr m_with_mesh_clsn;
    dExtSimpleModel_c m_model;
    MachineState* m_current_state;
    s32 m_deflected;
    s32 m_fire_variant;

    virtual ~daPropeller_Heyho_Fire_c();

    int behavior();
    int cleanup_resources();
    int init_resources();
    void on_pending_destroy();
    int render();
    void check_player_hit();
    int update_fly();
    int init_fly();
    int set_state(MachineState*);
    void update_model_matrix();
};

typedef char DaPropellerHeyhoFireCSizeMustBe0x35c[sizeof(daPropeller_Heyho_Fire_c) == 0x35c ? 1 : -1];

#endif
