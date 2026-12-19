#ifndef DAPGBBY_C_H
#define DAPGBBY_C_H
#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/terrain_query_actor.h"

struct daPly_c;

struct daPgBby_c : dActor_c {
    typedef int (daPgBby_c::*state_func)();
    struct MachineState {
        state_func enter;
        state_func update;
    };

    dExtAnmModel_c m_anm_model;
    dExtShadowModel_c m_shadow_model;
    dCcAc_c m_cyl_clsn;
    dBgCh_Actr m_with_mesh_clsn;

    FxVec3 m_spawn_pos;
    MachineState* m_state;
    daPly_c* m_carrier;

    dActor_c* m_mother;
    s32 mStateId;
    u16 m_respawn_timer;
    u8 m_sub_state;

    void check_respawn();
    void check_near_mother();
    void check_dive();
    int check_carrier_contact();
    int guard_step_height();
    void update_floor_and_walls(dBgCh_Actr* clsn);
    void update_model_and_shadow();
    int state_spat_out_update();
    int state_spat_out_enter();
    int state_eaten_update();
    int state_eaten_enter();
    int state_walk_to_mother_update();
    int state_walk_to_mother_enter();
    int state_held_update();
    int state_held_enter();
    int state_dive_update();
    int state_dive_enter();
    int state_keep_distance_update();
    int state_keep_distance_enter();
    void call_state_update();
    void call_state_enter();
    void change_state(int state);

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 behavior();
    virtual s32 render();
    virtual void on_pending_destroy();
    virtual s32 on_yoshi_try_eat();
    virtual void on_turn_into_egg(daPly_c& player);

    virtual ~daPgBby_c()
    { }
};

typedef char DaPgBbyCSizeMustBe0x370[sizeof(daPgBby_c) == 0x370 ? 1 : -1];

#endif
