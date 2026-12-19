#ifndef DAOBJC0WATER_C_H
#define DAOBJC0WATER_C_H

#include "game/actor/terrain_actor.h"
#include "engine/model/model_texture_srt.h"

struct daObjC0Water_c : dBgActor_c {
    virtual ~daObjC0Water_c() {}

    virtual int InitResources();
    virtual int CleanupResources();
    virtual int Behavior();
    virtual int Render();

    u8  pad_31e[0x2];
    dExtAnmTexSRT_c mTextureTransformer;          
    s32 mLoweredY;                                

    u32 mSoundID;                                 
    u16 mSoundTimer;                              
    u8  mWasJustDrained;                          
};

typedef char daObjC0Water_c_size_must_be_0x340[sizeof(daObjC0Water_c) == 0x340 ? 1 : -1];

#endif
