#ifndef DAOBJMCWATER_C_H
#define DAOBJMCWATER_C_H

#include "game/actor/terrain_actor.h"
#include "engine/model/model_texture_srt.h"

struct daObjMcWater_c : dBgActor_c {
    u8 pad_31e[0x2];
    dExtAnmTexSRT_c m_tex_transformer; 
    u8 pad_334[0x4];                 

    virtual ~daObjMcWater_c() {}

    virtual int init_resources();
    virtual int cleanup_resources();
    virtual int Behavior();
    virtual int Render();

    void spawn_waterfalls();
};

typedef char DaObjMcWaterCSizeMustBe0x338[sizeof(daObjMcWater_c) == 0x338 ? 1 : -1];

#endif
