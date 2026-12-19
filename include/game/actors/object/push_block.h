#ifndef DAOBJPUSHBLOCK_C_H
#define DAOBJPUSHBLOCK_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"
#include "engine/collision/terrain_query_actor.h"

struct dActor_c;
struct daPly_c;

struct daObjPushblock_c : dBgActor_c {
    dBgCh_Actr m_with_mesh_clsn;
    Vector3 m_home_pos;
    s32 m_ground_y;
    u32 m_slide_sound;
    dActor_c* m_linked_actor;

    virtual ~daObjPushblock_c()
    { }

    int init_resources();
    int cleanup_resources();
    int Behavior();
    int Render();

    void on_pushed(dActor_c& other);

    void on_hit_by_mega_char(daPly_c& player);

    void kill();
};

typedef char PushBlockSizeMustBe0x4f4[sizeof(daObjPushblock_c) == 0x4f4 ? 1 : -1];

#endif
