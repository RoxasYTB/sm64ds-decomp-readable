#ifndef DAPGDFDR_C_H
#define DAPGDFDR_C_H

#include "base_types.h"

#ifdef __cplusplus

#include "game/actor/terrain_actor.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_texture_pattern.h"
#include "engine/collision/hitbox_actor.h"

struct daPgDfdr_c : dBgActor_c {
    typedef void (daPgDfdr_c::*state_func)();
    struct MachineState {
        state_func m_init_slot;
        state_func m_behavior_slot;
    };

    dExtAnmModel_c m_anm_model;
    dExtAnmTexPat_c m_texture_sequence;
    dCcAc_c md_cc_ac_c;
    MachineState* m_state_table;
    s32 m_is_walking;
    s32 m_distance_left;
    u8 m_timer;
    u8 m_step_index;
    u8 pad_3da[0x2];

    virtual ~daPgDfdr_c()
    { }

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 behavior();
    virtual s32 render();
    virtual void on_pending_destroy();

    void call_state_behavior();
    void call_state_init();
    void set_state(int idx);
    int state_walk();
    void update_model_matrix();
    void init_state_walk();
    int state_turn();
    int init_state_turn();
};

typedef char DaPgDfdrCSizeMustBe0x3dc[sizeof(daPgDfdr_c) == 0x3dc ? 1 : -1];

#endif

#endif
