#ifndef DAOBJSLICEBLOCK_C_H
#define DAOBJSLICEBLOCK_C_H

#include "base_types.h"
#include "engine/collision/terrain_mesh_moving.h"

#include "game/actor/terrain_actor.h"

struct daObjSlIceBlock_c : dBgActor_c {
    u16 m_delay_timer;
    u8 m_num_to_big_ice;
    u8 pad_321[0x3];
    s32 m_min_pos_y;
    s32 m_sound_id;

    virtual ~daObjSlIceBlock_c();

    int behavior();
    int cleanup_resources();
    int init_resources();
    int render();

    virtual void on_hit_by_mega_char(daPly_c& player);
};

typedef char DaObjSlIceBlockCSizeMustBe0x32c[sizeof(daObjSlIceBlock_c) == 0x32c ? 1 : -1];

#endif
