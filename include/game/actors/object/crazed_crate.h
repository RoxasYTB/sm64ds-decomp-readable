#ifndef DABTTBK_C_H
#define DABTTBK_C_H
#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/terrain_query_actor.h"

struct daBttBk_c : dActor_c {
    typedef int (daBttBk_c::*state_func)();
    struct StateTableRow {
        state_func enter;
        state_func update;
    };

    dExtSimpleModel_c m_model;

    dExtShadowModel_c m_shadow_model;

    dCcAc_c md_cc_ac_c;

    dBgCh_Actr m_with_mesh_clsn;
    Mat4x3 m_shadow_mtx;
    StateTableRow* m_state_row;
    s32 m_state;
    dActor_c* m_carrier;

    virtual ~daBttBk_c();

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 behavior();
    virtual s32 render();
    virtual void on_pending_destroy();
    virtual s32 on_yoshi_try_eat();
    virtual void on_turn_into_egg(daPly_c& player);

    void handle_collision();
    void update_model_transform();
    int state_yoshi_mouth_main();
    int state_yoshi_mouth_init();
    int state_carried_main();
    int state_carried_init();
    int state_fall_main();
    int state_fall_init();
    void update_state();
    void enter_state();
    void set_state(int i);
};

typedef char DaBttBkCSizeMustBe0x378[sizeof(daBttBk_c) == 0x378 ? 1 : -1];

#endif
