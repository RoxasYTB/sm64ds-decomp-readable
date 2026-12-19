#ifndef DALUIGI_C_H
#define DALUIGI_C_H

#include "game/actor/game_actor.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_shadow.h"
#include "engine/model/model_texture_pattern.h"
#include "engine/math/matrix_types.h"

struct daPly_c;
struct DaLuigiState;

struct daLuigi_c : dActor_c {
    dExtAnmModel_c m_anm_model;
    dExtSimpleModel_c m_model;
    dExtShadowModel_c m_shadow_model;
    dExtAnmTexPat_c m_texture_sequences[2];
    DaLuigiState* m_state;
    Matrix4x3 m_shadow_matrix;

    virtual ~daLuigi_c()
    { }
    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 behavior();
    virtual s32 render();
    virtual void on_pending_destroy();

    int set_state(DaLuigiState* state, daPly_c* player);
    int enter_mirror(daPly_c* player);
    int execute_mirror(daPly_c* player);
    static void request_appear_fade();
};

typedef char DaLuigiCSizeMustBe0x20c[sizeof(daLuigi_c) == 0x20c ? 1 : -1];

typedef int (daLuigi_c::*da_luigi_state_fn)(daPly_c* player);
struct DaLuigiState {
    da_luigi_state_fn enter;
    da_luigi_state_fn execute;
};

#endif
