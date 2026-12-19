#ifndef DAOBJEWMICEBLOCK_C_H
#define DAOBJEWMICEBLOCK_C_H

#include "base_types.h"

#ifdef __cplusplus

#include "game/actor/terrain_actor.h"
#include "engine/path/path_cursor.h"

struct daObjEwmIceBlock_c : dBgActor_c {
    PathPtr mPath;
    s32 mPathNodeIdx;
    s32 mPathDir;

    virtual ~daObjEwmIceBlock_c();

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();
};

typedef char daObjEwmIceBlock_c_size_must_be_0x330[
    sizeof(daObjEwmIceBlock_c) == 0x330 ? 1 : -1];

#endif

#endif
