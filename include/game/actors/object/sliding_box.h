#ifndef DASLIDE_BOX_C_H
#define DASLIDE_BOX_C_H

#include "game/actor/terrain_actor.h"
#include "engine/collision/terrain_query_actor.h"

struct daSlide_Box_c : dBgActor_c {
    dActor_c *m_ship;
    dBgCh_Actr m_with_mesh_clsn;
    Vector3 m_base_pos;
    fx32 m_horz_pos;
    u32 m_sound_id;
    u8 m_state;
    u8 pad_4f5[0x3];

    virtual ~daSlide_Box_c();

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 Behavior();
    virtual s32 Render();

    void update_model();
};

typedef char DaSlideBoxCSizeMustBe0x4f8[
    sizeof(daSlide_Box_c) == 0x4f8 ? 1 : -1];

#endif
