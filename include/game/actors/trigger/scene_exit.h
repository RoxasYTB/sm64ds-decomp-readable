#ifndef DACHSCENE_C_H
#define DACHSCENE_C_H

#include "base_types.h"
#include "engine/math/matrix_types.h"

#ifdef __cplusplus
#include "game/actor/game_actor.h"

struct daChScene_c : dActor_c {
    Matrix4x3 mInvMat;

    virtual ~daChScene_c() {}

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void OnPendingDestroy();

    void LoadDestinationLevel();
};

typedef char daChScene_c_size_must_be_0x104[sizeof(daChScene_c) == 0x104 ? 1 : -1];

#endif

#endif
