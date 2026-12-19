#ifndef DAFRING_C_H
#define DAFRING_C_H
#include "base_types.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_texture_pattern.h"
#include "engine/model/model_material_anim.h"
#include "engine/model/model_texture_srt.h"

#include "game/actor/game_actor.h"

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
