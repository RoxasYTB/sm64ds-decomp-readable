#ifndef DAOBJTDWATER_C_H
#define DAOBJTDWATER_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"
#include "engine/model/model_texture_srt.h"

struct daObjTdWater_c : dBgActor_c {
    u8 pad_31e[0x2];

    dExtAnmTexSRT_c mTextureTransformer;

    virtual ~daObjTdWater_c() {}

    virtual s32   InitResources();
    virtual s32   CleanupResources();
    virtual s32   Behavior();
    virtual s32   Render();
};

typedef char daObjTdWater_c_size_must_be_0x334[sizeof(daObjTdWater_c) == 0x334 ? 1 : -1];

#endif
