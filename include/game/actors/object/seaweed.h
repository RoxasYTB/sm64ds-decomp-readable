#ifndef DAOBJWAKAME_C_H
#define DAOBJWAKAME_C_H

#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/model/model_animated.h"

struct daObjWakame_c : dActor_c {
    dExtAnmModel_c m_anm_model;

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 behavior();
    virtual s32 render();

    void update_model_transform();

    virtual ~daObjWakame_c()
    { }
};

typedef char DaObjWakameCSizeMustBe0x138[sizeof(daObjWakame_c) == 0x138 ? 1 : -1];

#endif
