#ifndef DAOBJEMMYUKA_C_H
#define DAOBJEMMYUKA_C_H

#include "base_types.h"

#ifdef __cplusplus

#include "game/actor/terrain_actor.h"
#include "engine/path/path_cursor.h"

struct daObjEmmYuka_c : dBgActor_c {
    u8 pad_31e[2];
    PathRef m_path;
    s32 m_node_index;
    s32 m_path_dir;

    virtual ~daObjEmmYuka_c();

    virtual int init_resources();
    virtual int cleanup_resources();
    virtual int behavior();
    virtual int render();
};

typedef char DaObjEmmYukaCSizeMustBe0x330[sizeof(daObjEmmYuka_c) == 0x330 ? 1 : -1];

#endif

#endif
