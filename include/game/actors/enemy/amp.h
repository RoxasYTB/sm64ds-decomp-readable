#ifndef DABRQ_C_H
#define DABRQ_C_H

#include "engine/model/model_simple.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/model/model_shadow.h"
#include "engine/model/model_texture_pattern.h"
#include "engine/model/model_texture_srt.h"
#include "engine/collision/terrain_query_actor.h"
#include "game/actor/game_actor.h"

struct daBrq_c : dActor_c {
    typedef s32 (daBrq_c::*state_fn)();
    struct MachineState {
        state_fn enter;
        state_fn update;
    };

    dExtAnmModel_c m_anm_model;
    dExtSimpleModel_c m_model;
    dExtAnmTexPat_c m_texture_sequence;
    dExtAnmTexSRT_c m_texture_transformer;
    dExtShadowModel_c m_shadow_model;
    dCcAcPos_c md_cc_ac_pos_c;
    dBgCh_Actr m_with_mesh_clsn;

    Mat4x3 m_mat4_x3;
    FxVec3 m_orbit_center;
    FxVec3 m_cylinder_offset;
    MachineState* m_state_handlers;
    s32 m_state;
    s32 m_turn_speed;
    u32 m_sound_handle;
    s16 m_orbit_angle;
    s16 m_spin_angle;
    u8 m_state_timer;
    u8 pad_431[0x3];

    virtual ~daBrq_c()
    { }

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 behavior();
    virtual s32 render();
    virtual void on_pending_destroy();

    void enter_state();
    void update_state();
    void set_state(s32 state);
    s32 enter_cooldown_state();
    s32 update_cooldown_state();
    s32 enter_active_state();
    s32 update_active_state();
    s32 enter_defeated_state();
    s32 update_defeated_state();
    s32 handle_player_collision();
    void update_model_transform();
};

typedef char DaBrqCStateSizeMustBe0x10[sizeof(daBrq_c::MachineState) == 0x10 ? 1 : -1];
typedef char DaBrqCSizeMustBe0x434[sizeof(daBrq_c) == 0x434 ? 1 : -1];

#endif
