#ifndef DAOBJEWMICEBLOCK_C_H
#define DAOBJEWMICEBLOCK_C_H

#include "base_types.h"

#ifdef __cplusplus

#include "game/actor/terrain_actor.h"
#include "engine/path/path_cursor.h"

struct daObjEwmIceBlock_c : dBgActor_c {
    PathPtr m_path;
    s32 m_path_node_idx;
    s32 m_path_dir;

    virtual ~daObjEwmIceBlock_c();

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 Behavior();
    virtual s32 Render();
};

typedef char DaObjEwmIceBlockCSizeMustBe0x330[
    sizeof(daObjEwmIceBlock_c) == 0x330 ? 1 : -1];

#endif

#endif
