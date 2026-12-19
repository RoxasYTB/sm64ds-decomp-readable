#ifndef DAFRING_C_H
#define DAFRING_C_H
#include "types.h"
#include "dExtAnmModel_c.h"
#include "dExtAnmTexPat_c.h"
#include "dExtAnmMaterial_c.h"
#include "dExtAnmTexSRT_c.h"

#include "dActor_c.h"

struct daFRing_c : dActor_c {
    dExtAnmModel_c mAnmModel1;
    dExtAnmTexPat_c mTextureSequence1;
    dExtAnmMaterial_c mMaterialChanger1;
    dExtAnmTexSRT_c mTextureTransformer1;
    dExtAnmModel_c mAnmModel2;
    dExtAnmTexPat_c mTextureSequence2;
    dExtAnmMaterial_c mMaterialChanger2;
    dExtAnmTexSRT_c mTextureTransformer2;
    u16 mFrame;
    u8 pad_216[0x2];

    virtual ~daFRing_c();

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();
};

typedef char daFRing_c_size_must_be_0x218[sizeof(daFRing_c) == 0x218 ? 1 : -1];

#endif
