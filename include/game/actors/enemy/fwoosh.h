#ifndef DAHYUHYU_C_H
#define DAHYUHYU_C_H

#include "base_types.h"

#ifdef __cplusplus

#include "game/actor/enemy.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/terrain_query_actor.h"

struct daHyuhyu_c;

struct DaHyuhyuCState {
    int (daHyuhyu_c::*enter)();
    int (daHyuhyu_c::*execute)();
};

struct daHyuhyu_c : dEnemyBase_c {
    dCcAc_c md_cc_ac_c;
    dBgCh_Actr m_with_mesh_clsn;
    dExtAnmModel_c m_anm_model;
    DaHyuhyuCState* m_state;
    u32 m_gust_particle;
    u32 m_gust_particle2;
    u8 pad_370[0x4];
    s32 m_variant;

    virtual ~daHyuhyu_c()
    { }

    virtual int init_resources();
    virtual int cleanup_resources();
    virtual int Behavior();
    virtual int Render();
    virtual void on_pending_destroy();
    virtual int on_yoshi_try_eat();
    virtual void on_turn_into_egg(daPly_c& player);
    virtual int on_aimed_at_with_egg();

    void handle_cylinder_hit();
    int state_gust_fly_main();
    int state_gust_fly_init();
    int state_blow_main();
    int state_blow_init();
    int state_wait_main();
    int state_wait_init();
    int set_state(DaHyuhyuCState* state);
    void update_model_transform();
};

typedef char DaHyuhyuCSizeMustBe0x378[sizeof(daHyuhyu_c) == 0x378 ? 1 : -1];

#endif

#endif
