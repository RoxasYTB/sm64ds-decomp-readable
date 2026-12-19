#ifndef DAOBJBKKILLERDAI_C_H
#define DAOBJBKKILLERDAI_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

struct daPly_c;

struct daObjBkKillerdai_c : dBgActor_c {
    u32 m_spawned_unique_id;

    virtual ~daObjBkKillerdai_c();

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void on_hit_by_mega_char(daPly_c &player);

    virtual void kill();
};

typedef char DaObjBkKillerdaiCSizeMustBe0x324[sizeof(daObjBkKillerdai_c) == 0x324 ? 1 : -1];

#endif
