#ifndef DABASABASA_C_H
#define DABASABASA_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"

struct daBasabasa_c : dEnemyBase_c {
    struct MachineState {
        int (daBasabasa_c::*enter)();
        int (daBasabasa_c::*execute)();
    };

    dCcAc_c md_cc_ac_c;
    dBgCh_Actr m_with_mesh_clsn;
    dExtAnmModel_c m_anm_model1;
    dExtAnmModel_c m_anm_model2;
    dExtShadowModel_c m_shadow_model;
    Mat4x3 m_shadow_matrix;
    MachineState* m_current_state;
    FxVec3 m_home_pos;
    s32 m_perch_timer;
    s16 m_target_angle_y;
    u8 pad_436[0x6];
    u8 m_is_flying;

    virtual ~daBasabasa_c();

    virtual s32 on_yoshi_try_eat();
    virtual void on_turn_into_egg(daPly_c& player);
    virtual s32 on_aimed_at_with_egg();

    int behavior();
    int cleanup_resources();
    int init_resources();
    void on_pending_destroy();
    int render();

    void check_touch();
    void update_model_transform();

    int set_state(MachineState* state);
    int enter_return();
    int execute_return();
    int enter_chase();
    int execute_chase();
    int enter_drop();
    int execute_drop();
    int enter_perch();
    int execute_perch();
};

typedef char DaBasabasaCSizeMustBe0x440[sizeof(daBasabasa_c) == 0x440 ? 1 : -1];

#endif
