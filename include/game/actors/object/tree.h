#ifndef DATREE_C_H
#define DATREE_C_H
#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/model/model_simple.h"

struct daTree_c : dActor_c {
    dExtSimpleModel_c m_model[5];

    virtual ~daTree_c()
    { }
    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void on_pending_destroy();
};

typedef char DaTreeCSizeMustBe0x264[sizeof(daTree_c) == 0x264 ? 1 : -1];

#endif
