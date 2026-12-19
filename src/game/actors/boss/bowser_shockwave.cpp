enum DaFRingCAssetId {
    ASSET_KPA_SHWAVE_BCA = 0x0383,
    ASSET_KPA_SHWAVE_BMD = 0x0384,
    ASSET_KPA_SHWAVE_BTP = 0x0385
};

#pragma defer_codegen off

#define FRING_REACH_PER_FRAME 0x22
#define FRING_LAST_FRAME 70
#define FRING_POLYGON_ID 0x13
#define FRING_MATERIAL_FLAGS 0x4000

#include "game/game_decls.h"
#include "game/actors/boss/bowser_shockwave.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"

int s_shockwave_band_scales[] = { 0x787, 0x800, 0x0f0f, 0x1000 };

extern AnimationFileRef g_kpa_shwave_animation_file;
extern TexPatternFileRef g_kpa_shwave_texture_sequence_file;
extern ModelFileRef g_kpa_shwave_model_file;

extern BMAFile s_f_ring_mat_anim;
extern BTAFile s_f_ring_tex_anim;

daFRing_c::~daFRing_c()
{ }

s32 daFRing_c::cleanup_resources()
{
    g_kpa_shwave_model_file.release();
    g_kpa_shwave_animation_file.release();
    g_kpa_shwave_texture_sequence_file.release();
    return 1;
}

s32 daFRing_c::render()
{
    m_texture_sequence1.refresh_frame(m_anm_model1.data);
    m_texture_sequence2.refresh_frame(m_anm_model2.data);
    m_material_changer1.refresh_frame(m_anm_model1.data);
    m_material_changer2.refresh_frame(m_anm_model2.data);
    m_texture_transformer1.refresh_frame(m_anm_model1.data);
    m_texture_transformer2.refresh_frame(m_anm_model2.data);
    m_anm_model1.render(0);
    FxVec3 scale;
    scale.x = FX32_CONST(0.5);
    scale.y = FX32_CONST(0.5);
    scale.z = FX32_CONST(0.5);
    m_anm_model2.render(&scale);
    return 1;
}

s32 daFRing_c::behavior()
{
    m_frame++;
    daPly_c* player = closest_player();
    unsigned int frame = m_frame;
    int reach = frame * FRING_REACH_PER_FRAME;
    if (player != 0 && frame < FRING_LAST_FRAME && player->m_is_airborne == 0) {
        int dist = vec3_horz_dist(&m_pos, &player->m_pos);
        int band0 = reach * s_shockwave_band_scales[0];
        int band1 = reach * s_shockwave_band_scales[1];
        int band2 = reach * s_shockwave_band_scales[2];
        int band3 = reach * s_shockwave_band_scales[3];
        if ((band0 < dist && dist < band1) || (band2 < dist && dist < band3))
            player->shock(1);
    }
    m_texture_sequence1.advance();
    m_texture_sequence2.advance();
    m_material_changer1.advance();
    m_material_changer2.advance();
    m_texture_transformer1.advance();
    m_texture_transformer2.advance();
    static_cast<dExtFrameCtrl_c&>(m_anm_model1).advance();
    static_cast<dExtFrameCtrl_c&>(m_anm_model2).advance();
    matrix4_x3_from_translation(&m_anm_model1.mat4x3, m_pos.x >> 3, m_pos.y >> 3, m_pos.z >> 3);
    matrix4_x3_from_translation(&m_anm_model2.mat4x3, m_pos.x >> 3, m_pos.y >> 3, m_pos.z >> 3);
    if (static_cast<dExtFrameCtrl_c&>(m_anm_model1).finished())
        mark_for_destruction();
    return 1;
}

s32 daFRing_c::init_resources()
{
    m_anm_model1.set_file(dExtSimpleModel_c::load_file(g_kpa_shwave_model_file), 1, FRING_POLYGON_ID);
    m_anm_model2.set_file((BMDFile*)g_kpa_shwave_model_file.file_ptr, 1, FRING_POLYGON_ID);

    dExtFrameCtrl_c::load_file(g_kpa_shwave_animation_file);
    dExtAnmTexPat_c::load_file(g_kpa_shwave_texture_sequence_file);

    m_anm_model1.set_material_flags(FRING_MATERIAL_FLAGS);
    m_anm_model2.set_material_flags(FRING_MATERIAL_FLAGS);

    m_anm_model1.set_anim((BCAFile*)g_kpa_shwave_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    m_anm_model2.set_anim((BCAFile*)g_kpa_shwave_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0);

    dExtAnmTexPat_c::prepare(
            *(BMDFile*)g_kpa_shwave_model_file.file_ptr,
            *(BTPFile*)g_kpa_shwave_texture_sequence_file.file_ptr
    );
    dExtAnmTexPat_c::prepare(
            *(BMDFile*)g_kpa_shwave_model_file.file_ptr,
            *(BTPFile*)g_kpa_shwave_texture_sequence_file.file_ptr
    );
    m_texture_sequence1.set_file(
            *(BTPFile*)g_kpa_shwave_texture_sequence_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
    );
    m_texture_sequence2.set_file(
            *(BTPFile*)g_kpa_shwave_texture_sequence_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
    );

    dExtAnmMaterial_c::prepare(*(BMDFile*)g_kpa_shwave_model_file.file_ptr, s_f_ring_mat_anim);
    dExtAnmMaterial_c::prepare(*(BMDFile*)g_kpa_shwave_model_file.file_ptr, s_f_ring_mat_anim);
    m_material_changer1.set_file(s_f_ring_mat_anim, ANIM_PLAY_ONCE, FX32_CONST(1.0), 0);
    m_material_changer2.set_file(s_f_ring_mat_anim, ANIM_PLAY_ONCE, FX32_CONST(1.0), 0);

    dExtAnmTexSRT_c::prepare(*(BMDFile*)g_kpa_shwave_model_file.file_ptr, s_f_ring_tex_anim);
    dExtAnmTexSRT_c::prepare(*(BMDFile*)g_kpa_shwave_model_file.file_ptr, s_f_ring_tex_anim);
    m_texture_transformer1.set_file(s_f_ring_tex_anim, ANIM_PLAY_ONCE, FX32_ONE, 0);
    m_texture_transformer2.set_file(s_f_ring_tex_anim, ANIM_PLAY_ONCE, FX32_ONE, 0);

    m_frame = 0;
    return 1;
}

ModelFileRef g_kpa_shwave_model_file(ASSET_KPA_SHWAVE_BMD);
AnimationFileRef g_kpa_shwave_animation_file(ASSET_KPA_SHWAVE_BCA);
TexPatternFileRef g_kpa_shwave_texture_sequence_file(ASSET_KPA_SHWAVE_BTP);

u8 s_f_ring_bss_tail[0xc];

daFRing_c* da_f_ring_c_class_init(void)
{
    return new daFRing_c;
}
