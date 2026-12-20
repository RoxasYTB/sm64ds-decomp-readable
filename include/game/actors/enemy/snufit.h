#ifndef DAYUREI_MUCHO_C_H
#define DAYUREI_MUCHO_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"

struct daYurei_Mucho_c : dEnemyBase_c {
    struct MachineState {
        int (daYurei_Mucho_c::*m_enter)();
        int (daYurei_Mucho_c::*m_main)();
    };

    dCcAc_c md_cc_ac_c;
    dBgCh_Actr m_with_mesh_clsn;
    dExtAnmModel_c m_anm_model;
    dExtShadowModel_c m_shadow_model;

    Mat4x3 m_shadow_mat;
    MachineState* m_current_state;

    FxVec3 m_shot_pos;

    FxVec3 m_home_pos;

    s32 m_bob_angle;
    s32 m_shot_count;
    s16 m_target_angle;
    u8 pad_3e2[2];

    virtual ~daYurei_Mucho_c()
    { }

    virtual s32 on_yoshi_try_eat();
    virtual void on_turn_into_egg(daPly_c& player);
    virtual s32 on_aimed_at_with_egg();

    int behavior();
    int cleanup_resources();
    int init_resources();
    void on_pending_destroy();
    int render();

    void update_model_transform();
    int change_state(MachineState* state);
    int enter_idle();
    int update_idle();
    int enter_chase();
    int update_chase();
    short enter_shoot();
    int update_shoot();
    int enter_bumped();
    int update_bumped();
    void handle_collision();
    void kill_with_coins();
};

typedef char DaYureiMuchoCSizeMustBe0x3e4[sizeof(daYurei_Mucho_c) == 0x3e4 ? 1 : -1];

#endif
