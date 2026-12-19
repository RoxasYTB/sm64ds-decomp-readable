#ifndef DAOBJHEART_C_H
#define DAOBJHEART_C_H

#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"

struct daObjHeart_c : dActor_c {
    dExtAnmModel_c m_anm_model;

    dCcAc_c md_cc_ac_c;

    s32 m_anim_speed;
    u8 m_heal_timer;
    u8 m_was_touched;

    virtual ~daObjHeart_c();
    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 Behavior();
    virtual s32 Render();

    void update_model_matrix();
};

typedef char DaObjHeartCSizeMustBe0x174[sizeof(daObjHeart_c) == 0x174 ? 1 : -1];

#endif
