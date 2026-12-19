#ifndef DAOBJTTWATER_C_H
#define DAOBJTTWATER_C_H

#include "base_types.h"
#include "engine/collision/terrain_mesh_moving.h"

#include "game/actor/terrain_actor.h"
#include "engine/model/model_texture_srt.h"

struct daObjTtWater_c : dBgActor_c {
    u8  pad_31e[0x2];
    dExtAnmTexSRT_c m_texture_transformer;
    s32 m_min_pos_y;

    s32 m_sound_id;
    u16 m_sound_timer;

    virtual ~daObjTtWater_c();

    int Behavior();
    int cleanup_resources();
    int init_resources();
    int Render();
};

typedef char DaObjTtWaterCSizeMustBe0x340[sizeof(daObjTtWater_c) == 0x340 ? 1 : -1];

#endif
