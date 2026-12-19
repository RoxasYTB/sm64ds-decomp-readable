#ifndef DAMCFLAG_C_H
#define DAMCFLAG_C_H
#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/model/model_animated.h"

struct daMcFlag_c : dActor_c {
    dExtAnmModel_c m_anm_model;

    virtual ~daMcFlag_c()
    { }

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 behavior();
    virtual s32 render();
};

typedef char DaMcFlagCSizeMustBe0x138[sizeof(daMcFlag_c) == 0x138 ? 1 : -1];

#endif
