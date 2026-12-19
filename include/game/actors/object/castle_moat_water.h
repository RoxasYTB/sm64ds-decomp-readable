#ifndef DAOBJMCWATER_C_H
#define DAOBJMCWATER_C_H

#include "game/actor/terrain_actor.h"
#include "engine/model/model_texture_srt.h"

struct daObjMcWater_c : dBgActor_c {
    u8 pad_31e[0x2];
    dExtAnmTexSRT_c mTexTransformer; 
    u8 pad_334[0x4];                 

    virtual ~daObjMcWater_c() {}

    virtual int InitResources();
    virtual int CleanupResources();
    virtual int Behavior();
    virtual int Render();

    void SpawnWaterfalls();
};

typedef char daObjMcWater_c_size_must_be_0x338[sizeof(daObjMcWater_c) == 0x338 ? 1 : -1];

#endif
