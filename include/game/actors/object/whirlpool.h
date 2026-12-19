#ifndef DAWATER_TATUMAKI_C_H
#define DAWATER_TATUMAKI_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/model/model_shadow.h"
#include "engine/model/model_texture_srt.h"
#include "engine/collision/terrain_query_actor.h"

struct daWater_Tatumaki_c : dEnemyBase_c {
    struct MachineState {
        int (daWater_Tatumaki_c::*enter)();
        int (daWater_Tatumaki_c::*execute)();
    };

    const MachineState* m_state;
    dExtAnmModel_c m_anm_model;
    dExtAnmTexSRT_c m_texture_transformer;

    s32 m_player_killed;
    s32 m_unused_word;

    s32 m_pull_height;
    s32 m_pull_radius;
    FxVec3 m_pull_pos;
    FxVec3 m_center;
    s16 m_pull_angle;
    s16 m_pull_spin;
    u32 mParticleID;

    virtual ~daWater_Tatumaki_c();

    int state_drag();
    int init_state_drag();
    int state_spin();
    int init_state_spin();
    int set_state(const MachineState*);
    void update_model_matrix();

    int behavior();
    int init_resources();
    int render();
    int cleanup_resources();
    void on_pending_destroy();
};

typedef char DaWaterTatumakiCSizeMustBe0x1bc[sizeof(daWater_Tatumaki_c) == 0x1bc ? 1 : -1];

#endif
