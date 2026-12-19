#ifndef DACAMTAG_C_H
#define DACAMTAG_C_H

#include "game/actor/game_actor.h"

struct daCamTag_c : dActor_c {
    virtual ~daCamTag_c() {}

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void OnPendingDestroy();
};

typedef char daCamTag_c_size_must_be_0xd4[sizeof(daCamTag_c) == 0xd4 ? 1 : -1];

#endif
