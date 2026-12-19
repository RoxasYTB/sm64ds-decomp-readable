enum DAMcFlagAssetId {
    ASSET_MC_FLAG_BMD = 0x068d,
    ASSET_MC_FLAG_WAIT_BCA = 0x068e
};

#include "game/actors/object/castle_flag.h"
#include "engine/file/shared_file_ref.h"
#include "engine/math/matrix_stack.h"
#include "game/actor/spawn_params.h"

extern ModelFileRef g_mc_flag_model_file;
extern AnimationFileRef g_mc_flag_wait_animation_file;

daMcFlag_c* da_mc_flag_c_class_init()
{
    return new daMcFlag_c();
}

s32 daMcFlag_c::init_resources()
{
    m_anm_model.set_file(dExtSimpleModel_c::load_file(g_mc_flag_model_file), 1, -1);
    m_anm_model.set_anim(dExtFrameCtrl_c::load_file(g_mc_flag_wait_animation_file), ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

s32 daMcFlag_c::behavior()
{
    m_anm_model.advance();
    matrix4_x3_from_rotation_y(&m_anm_model.mat4x3, m_angle.y);
    m_anm_model.mat4x3.t.x = m_pos.x >> 3;
    m_anm_model.mat4x3.t.y = m_pos.y >> 3;
    m_anm_model.mat4x3.t.z = m_pos.z >> 3;
    return 1;
}

s32 daMcFlag_c::render()
{
    m_anm_model.render(0);
    return 1;
}

s32 daMcFlag_c::cleanup_resources()
{
    g_mc_flag_model_file.release();
    g_mc_flag_wait_animation_file.release();
    return 1;
}

ModelFileRef g_mc_flag_model_file(ASSET_MC_FLAG_BMD);
AnimationFileRef g_mc_flag_wait_animation_file(ASSET_MC_FLAG_WAIT_BCA);

extern "C" {
u32 s_mc_flag_bss_tail[2];
}

extern "C" SpawnInfo<daMcFlag_c> g_profile_mc_flag
        = { da_mc_flag_c_class_init, 342, 342, 0x20000003, 0x000c8000, 0x000c8000, 0x03000000, 0x00000000 };

#pragma explicit_zero_data on
extern "C" u32 s_mc_flag_zero_data[1] = { 0 };
#pragma explicit_zero_data off
