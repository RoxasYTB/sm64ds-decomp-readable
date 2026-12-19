#ifndef DAOBJPOWERUPITEM_C_H
#define DAOBJPOWERUPITEM_C_H

#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/terrain_query_actor.h"

struct daObjPowerUpItem_c : dActor_c {
    dExtSimpleModel_c m_close_model;

    dExtSimpleModel_c m_open_model;

    dExtShadowModel_c m_shadow_model;
    Matrix4x3 m_shadow_mat;

    dCcAc_c md_cc_ac_c;

    dBgCh_Actr m_with_mesh_clsn;

    s32 m_ground_y;

    s32 m_state;

    u32 m_effect_handle;

    u16 m_wobble_angle;

    u8  m_life_timer;
    u8  m_wobble_timer;

    virtual ~daObjPowerUpItem_c();

    virtual s32  init_resources();
    virtual s32  cleanup_resources();
    virtual s32  Behavior();
    virtual s32  Render();
    virtual s32  on_yoshi_try_eat();

    void begin_launched();
    void state_launched();
    void begin_opening();
    void state_opening();
    void begin_resting();
    void state_resting();
    void set_state(int i);
    void update_state();

    void check_pickup();
    void drop_shadow();
    void update_matrices();
};

typedef char DaObjPowerUpItemCSizeMustBe0x3cc[sizeof(daObjPowerUpItem_c) == 0x3cc ? 1 : -1];

#endif
