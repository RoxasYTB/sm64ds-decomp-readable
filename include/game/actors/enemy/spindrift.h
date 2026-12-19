#ifndef DAHUWA_C_H
#define DAHUWA_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"

struct daHuwa_c : dEnemyBase_c {
    dExtAnmModel_c m_anm_model;
    dExtShadowModel_c m_shadow_model;
    dCcAc_c md_cc_ac_c;
    dBgCh_Actr m_with_mesh_clsn;

    Vector3 m_home_pos;
    s16 m_target_ang_y;
    u8 m_state;
    u8 pad_39b[0x1];

    virtual ~daHuwa_c();

    virtual s32 on_yoshi_try_eat();
    virtual void on_turn_into_egg(daPly_c& player);
    virtual s32 on_aimed_at_with_egg();

    int Behavior();
    int cleanup_resources();
    int init_resources();
    int Render();

    void kill_with_coins();
    void handle_cylinder_hit();
    void update_model_transform();
};

typedef char DaHuwaCSizeMustBe0x39c[sizeof(daHuwa_c) == 0x39c ? 1 : -1];

#endif
