#ifndef DASHL_C_H
#define DASHL_C_H

#include "base_types.h"
#include "game/actor/enemy.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/collision/hitbox_actor.h"

struct ShlState;

struct daShl_c : dEnemyBase_c {
    dCcAc_c md_cc_c;
    dBgCh_Actr m_mesh_clsn;
    dExtSimpleModel_c m_model;
    dExtShadowModel_c m_shadow_model;
    dCcAc_c md_cc_c2;

    ShlState *m_state;

    Vector3 m_spawn_pos;
    s16 m_spawn_angle_y;
    u8  pad_3be[0x2];
    daPly_c *m_carrier;

    u8  m_model_index;
    u8  m_variant;

    u8  m_despawn_timer;
    u8  pad_3c7[0x1];
    s32 m_particle_handle_3c_8;
    s32 m_particle_handle_3cc;
    s32 m_particle_handle_3d_0;
    s32 m_particle_handle_3d_4;
    s32 m_sound_handle;
    s32 m_sound_id;

    virtual ~daShl_c() {}

    virtual s32  init_resources();
    virtual s32  cleanup_resources();
    virtual s32  Behavior();
    virtual s32  Render();
    virtual void on_pending_destroy();
    virtual int  on_yoshi_try_eat();

    void vanish_on_water();
    void update_ride_trail();
    void handle_player_touch();
    void update_model_and_shadow();
    int on_kicked(dActor_c *kicker);
    int on_jumped_on(dActor_c *player);
    int st_held_main();
    int st_held_init();
    int st_ridden_main();
    int st_ridden_init();
    int st_sliding_main();
    int st_sliding_init();
    int st_idle_main();
    int st_idle_init();
    int set_state(ShlState *state);
};

typedef char DaShlCSizeMustBe0x3e0[sizeof(daShl_c) == 0x3e0 ? 1 : -1];

#endif
