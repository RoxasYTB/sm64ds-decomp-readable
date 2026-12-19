#ifndef DAFRING_C_H
#define DAFRING_C_H
#include "base_types.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_texture_pattern.h"
#include "engine/model/model_material_anim.h"
#include "engine/model/model_texture_srt.h"

#include "game/actor/game_actor.h"

struct daFRing_c : dActor_c {
    dExtAnmModel_c m_anm_model1;
    dExtAnmTexPat_c m_texture_sequence1;
    dExtAnmMaterial_c m_material_changer1;
    dExtAnmTexSRT_c m_texture_transformer1;
    dExtAnmModel_c m_anm_model2;
    dExtAnmTexPat_c m_texture_sequence2;
    dExtAnmMaterial_c m_material_changer2;
    dExtAnmTexSRT_c m_texture_transformer2;
    u16 m_frame;
    u8 pad_216[0x2];

    virtual ~daFRing_c();

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 behavior();
    virtual s32 render();
};

typedef char DaFRingCSizeMustBe0x218[sizeof(daFRing_c) == 0x218 ? 1 : -1];

#endif
