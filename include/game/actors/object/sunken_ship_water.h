#ifndef DAOBJKSWATER_C_H
#define DAOBJKSWATER_C_H

#include "game/actor/terrain_actor.h"
#include "engine/model/model_texture_srt.h"

struct daObjKsWater_c : dBgActor_c {
    virtual ~daObjKsWater_c() {}

    virtual int InitResources();
    virtual int CleanupResources();
    virtual int Behavior();
    virtual int Render();

    u8  pad_31e[0x2];
    dExtAnmTexSRT_c mTextureTransformer;          
    s32 mOriginalPosY;                            

    u8  mChestsOpen;                              
    u8  pad_339[0x3];
    s32 mSoundID;                                 
};

typedef char daObjKsWater_c_size_must_be_0x340[sizeof(daObjKsWater_c) == 0x340 ? 1 : -1];

#endif
