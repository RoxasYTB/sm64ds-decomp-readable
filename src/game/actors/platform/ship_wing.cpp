enum DAObjRcHaneAssetId {
    ASSET_RC_HANE_BMD = 0x06a6
};

#include "game/actor/spawn_params.h"
#include "game/game_common.h"
#include "game/actors/platform/ship_wing.h"
#include "engine/model/model_simple.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_ids.h"

#define OBJ_RC_HANE_POS_SHIFT 3

#define OBJ_RC_HANE_MIRROR_PITCH 0x2400
#define OBJ_RC_HANE_YAW_SWING 0x2000
#define OBJ_RC_HANE_PITCH_SWING 0x800
#define OBJ_RC_HANE_SOUND_FRAMES 64

extern ModelFileRef g_rc_hane_model_file;

daObjRc_Hane_c* da_obj_rc_hane_c_class_init()
{
    return new daObjRc_Hane_c();
}

s32 daObjRc_Hane_c::init_resources()
{
    BMDFile* file = dExtSimpleModel_c::load_file(g_rc_hane_model_file);
    m_model.set_file(file, 1, -1);

    m_reverse_motion = create_param & 1;
    m_play_sound = (create_param >> 8) & 1;
    if (m_reverse_motion != 0) {
        m_angle.x += OBJ_RC_HANE_MIRROR_PITCH;
        m_angle.y += DEG(180);
        m_angle.z += DEG(180);
    }

    m_base_angle_x = m_angle.x;
    m_base_angle_y = m_angle.y;
    m_base_angle_z = m_angle.z;
    m_frame = 0;
    return 1;
}

s32 daObjRc_Hane_c::behavior()
{
    s16 a = m_frame << 10;
    if (m_reverse_motion == 0) {
        m_angle.y = m_base_angle_y + FX_MUL(FX_SinIdx((u16)a >> 4), OBJ_RC_HANE_YAW_SWING);
        m_angle.x = m_base_angle_x + FX_MUL(FX_CosIdx((u16)a >> 4), OBJ_RC_HANE_PITCH_SWING);
    } else {
        m_angle.y = m_base_angle_y - FX_MUL(FX_SinIdx((u16)a >> 4), OBJ_RC_HANE_YAW_SWING);
        m_angle.x = m_base_angle_x + FX_MUL(FX_CosIdx((u16)a >> 4), OBJ_RC_HANE_PITCH_SWING);
    }

    m_frame++;

    if (m_play_sound != 0) {
        if (m_frame == OBJ_RC_HANE_SOUND_FRAMES) {
            Audio::play_bank3(NCS_SE_SCT_SHIP_ROW, m_cam_space_pos);
            m_frame = 0;
        }
    }

    update_model_transform();
    return 1;
}

s32 daObjRc_Hane_c::render()
{
    m_model.render(0);
    return 1;
}

void daObjRc_Hane_c::update_model_transform()
{
    FxVec3 v;

    vec3_asr(&v, &m_pos, OBJ_RC_HANE_POS_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, v.x, v.y, v.z);

    matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, m_angle.y);
    matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, m_angle.x);
    matrix4_x3_apply_in_place_to_rotation_z(&g_scratch_mtx, m_angle.z);

    m_model.mat4x3 = g_scratch_mtx;
}

s32 daObjRc_Hane_c::cleanup_resources()
{
    g_rc_hane_model_file.release();
    return 1;
}

ModelFileRef g_rc_hane_model_file(ASSET_RC_HANE_BMD);

extern "C" SpawnInfo<daObjRc_Hane_c> g_profile_rc_hane = {
    da_obj_rc_hane_c_class_init, 125, 255, 0x00000002, 0x00000000, 0x001f4000, 0x01f40000, 0x01f40000
};
