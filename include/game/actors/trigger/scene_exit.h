#ifndef DACHSCENE_C_H
#define DACHSCENE_C_H

#include "base_types.h"
#include "engine/math/matrix_types.h"

#ifdef __cplusplus
#include "game/actor/game_actor.h"

struct daChScene_c : dActor_c {
    Matrix4x3 m_inv_mat;

    virtual ~daChScene_c()
    { }

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void on_pending_destroy();

    void load_destination_level();
};

typedef char DaChSceneCSizeMustBe0x104[sizeof(daChScene_c) == 0x104 ? 1 : -1];

#endif

#endif
