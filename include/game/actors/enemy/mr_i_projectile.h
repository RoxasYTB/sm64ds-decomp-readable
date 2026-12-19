#ifndef DAEYBM_C_H
#define DAEYBM_C_H

#include "engine/collision/hitbox_actor_position.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"
#include "game/actor/game_actor.h"
#include "engine/math/matrix_types.h"

struct daEyBm_c : dActor_c {
    dExtShadowModel_c m_shadow_model;
    dCcAcPos_c md_cc_ac_pos_c;
    dBgCh_Actr m_with_mesh_clsn;
    Matrix4x3 m_matrix;

    u32 m_particle1;
    u32 m_particle2;
    u16 m_life_timer;
    u8 pad_332[0x2];

    virtual ~daEyBm_c()
    { }

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 behavior();
    virtual s32 render();
    virtual void on_pending_destroy();
    virtual int on_yoshi_try_eat();

private:
    void spawn_destroy_effect();
    void update_collision(dBgCh_Actr& collision);
    void hurt_player();
    void update_shadow();
};

typedef char DaEyBmCSizeMustBe0x334[sizeof(daEyBm_c) == 0x334 ? 1 : -1];

#endif
