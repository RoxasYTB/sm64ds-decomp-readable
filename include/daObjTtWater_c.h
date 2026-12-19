#ifndef DAOBJTTWATER_C_H
#define DAOBJTTWATER_C_H

#include "types.h"
#include "dBgW_KcMbg.h"

#include "dBgActor_c.h"
#include "dExtAnmTexSRT_c.h"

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
