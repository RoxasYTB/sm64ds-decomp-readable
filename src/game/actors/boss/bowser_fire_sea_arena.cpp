enum DaKpa2BgCAssetId {
    ASSET_KB2_STAGE_BMD = 0x0623,
    ASSET_KB2_STAGE_KCL = 0x0624
};

#pragma defer_codegen off

#include "game/game_common.h"
#include "game/actors/boss/bowser_fire_sea_arena.h"
#include "engine/file/shared_file_ref.h"
#include "game/actor/spawn_params.h"
#include "engine/collision/terrain_world.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"

#define KPA2_BG_POS_SHIFT 3

struct CLPSBlock;

extern ModelFileRef da_kpa2_bg_c_model_file;
extern CollisionFileRef da_kpa2_bg_c_clsn_file;
extern CLPSBlock s_kpa2_bg_clps;

int sound_play_if_not_active(int handle, int a, int b, short c);

daKpa2Bg_c::~daKpa2Bg_c()
{ }

void daKpa2Bg_c::play_tilt_sound()
{
    m_sound_handle = sound_play_if_not_active(m_sound_handle, NCS_SEQARC_SCENE, NCS_SE_SCL_STAGE_SLOPE, 0);
}

void daKpa2Bg_c::update_clsn_matrix()
{
    matrix4_x3_from_translation(&g_scratch_mtx, m_pos.x, m_pos.y, m_pos.z);
    matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, m_angle.x);
    matrix4_x3_apply_in_place_to_rotation_z(&g_scratch_mtx, m_angle.z);
    m_clsn_mat = g_scratch_mtx;
    m_moving_mesh_collider2.transform(m_clsn_mat, m_angle.y);
}

void daKpa2Bg_c::update_model_matrix()
{
    FxVec3 pos;
    vec3_asr(&pos, &m_pos, KPA2_BG_POS_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, pos.x, pos.y, pos.z);
    matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, m_angle.x);
    matrix4_x3_apply_in_place_to_rotation_z(&g_scratch_mtx, m_angle.z);
    m_model2.mat4x3 = g_scratch_mtx;
}

s32 daKpa2Bg_c::cleanup_resources()
{
    if (m_moving_mesh_collider2.is_enabled()) {
        m_moving_mesh_collider2.disable();
    }
    da_kpa2_bg_c_model_file.release();
    da_kpa2_bg_c_clsn_file.release();
    return 1;
}

s32 daKpa2Bg_c::render()
{
    m_model2.render(0);
    return 1;
}

s32 daKpa2Bg_c::behavior()
{
    m_angle.x += m_angle_x_speed;
    m_angle.y += m_angle_y_speed;
    m_angle.z += m_angle_z_speed;

    update_model_matrix();
    update_clsn_matrix();
    return 1;
}

int daKpa2Bg_c::init_resources()
{
    m_model2.set_file(dExtSimpleModel_c::load_file(da_kpa2_bg_c_model_file), 1, -1);
    update_clsn_matrix();
    m_moving_mesh_collider2.set_file(
            dBgW_Kc::load_file(da_kpa2_bg_c_clsn_file),
            m_clsn_mat,
            FX32_CONST(1.0),
            m_angle.y,
            *(&s_kpa2_bg_clps)
    );
    m_moving_mesh_collider2.set_before_clsn_callback(&dBgW::update_pos_and_angs);
    m_moving_mesh_collider2.enable_for(this);
    m_angle_x_speed = 0;
    m_angle_y_speed = 0;
    m_angle_z_speed = 0;
    m_sound_handle = 0;
    return 1;
}

daKpa2Bg_c* da_kpa2_bg_c_class_init(void)
{
    return new daKpa2Bg_c;
}

extern "C" SpawnInfo<daKpa2Bg_c> g_profile_koopa2_bg
        = { da_kpa2_bg_c_class_init, 0x00a6, 0x0091, 0, 0, 0x01388000, 0x01388000, 0x01388000 };

ModelFileRef da_kpa2_bg_c_model_file(ASSET_KB2_STAGE_BMD);
CollisionFileRef da_kpa2_bg_c_clsn_file(ASSET_KB2_STAGE_KCL);
