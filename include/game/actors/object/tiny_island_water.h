#ifndef DAOBJTTWATER_C_H
#define DAOBJTTWATER_C_H

#include "base_types.h"
#include "engine/collision/terrain_mesh_moving.h"

#include "game/actor/terrain_actor.h"
#include "engine/model/model_texture_srt.h"

struct daObjTtWater_c : dBgActor_c {
    u8  pad_31e[0x2];
    dExtAnmTexSRT_c mTextureTransformer;
    s32 mMinPosY;

    s32 mSoundID;
    u16 mSoundTimer;

    virtual ~daObjTtWater_c();

    int Behavior();
    int CleanupResources();
    int InitResources();
    int Render();
};

typedef char daObjTtWater_c_size_must_be_0x340[sizeof(daObjTtWater_c) == 0x340 ? 1 : -1];

#endif
