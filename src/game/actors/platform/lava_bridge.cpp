#include "game/game_common.h"
#include "game/actors/platform/lava_bridge.h"
#include "game/actor/spawn_params.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "engine/collision/terrain_world.h"
#include "engine/collision/terrain_mesh.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"

#define OBJ_FL_LONDON_INIT_RESOURCES_COOLDOWN_FRAMES 15
#define OBJ_FL_LONDON_BEHAVIOR_COOLDOWN_FRAMES 15

struct CLPSBlock;

enum DaObjFlLondonCAssetId {
    ASSET_FL_LONDON_BMD = 0x05fd,
    ASSET_FL_LONDON_KCL = 0x05fe
};

extern ModelFile g_fl_london_model_file;
extern ClsnFile g_fl_london_collision_file;
extern CLPSBlock s_fl_london_clps_block;

daObjFl_London_c *da_obj_fl_london_c_class_init() {
    return new daObjFl_London_c();
}

extern "C" SpawnInfo<daObjFl_London_c> g_profile_fl_london = {
    da_obj_fl_london_c_class_init,
    0x0049,
    0x0119,
    0x00000002,
    0x00100000,
    0x00300000,
    0x02000000,
    0x00000000,
};

s32 daObjFl_London_c::init_resources() {
    BMDFile *f = dExtSimpleModel_c::load_file(g_fl_london_model_file);
    m_model.set_file(f, 1, -1);
    update_model_matrix();
    update_clsn_pos_and_rot();
    KCLFile *k = dBgW_Kc::load_file(g_fl_london_collision_file);
    m_mesh_collider.set_file(k, m_clsn_mat, FX32_CONST(1.0), m_angle.y, s_fl_london_clps_block);
    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_with_transform);
    m_flag = 0;
    m_cooldown = OBJ_FL_LONDON_INIT_RESOURCES_COOLDOWN_FRAMES;
    return 1;
}

s32 daObjFl_London_c::Behavior() {
    if (dec_if_above0_byte(&m_cooldown) == 0) {
        if (m_flag == 0) {
            m_prev_angle.z -= DEG(1.40625);
            if (m_prev_angle.z <= -DEG(45)) {
                m_prev_angle.z = -DEG(45);
                m_cooldown = OBJ_FL_LONDON_BEHAVIOR_COOLDOWN_FRAMES;
                m_flag = 1;
            }
        } else {
            m_prev_angle.z += DEG(1.40625);
            if (m_prev_angle.z >= 0) {
                m_prev_angle.z = 0;
                m_cooldown = OBJ_FL_LONDON_BEHAVIOR_COOLDOWN_FRAMES;
                m_flag = 0;
            }
        }
    } else {
        if (m_cooldown == 1) {
            if (m_flag == 0)
                Sound::play_bank3(NCS_SE_SCT_OPENBRIDGE, m_cam_space_pos);
            else
                Sound::play_bank3(NCS_SE_SCT_CLOSEBRIDGE, m_cam_space_pos);
        }
    }
    m_angle.z = m_prev_angle.z;
    update_model_matrix();
    if (is_clsn_in_range(0, 0))
        update_clsn_pos_and_rot();
    return 1;
}

s32 daObjFl_London_c::Render() {
    m_model.Render(0);
    return 1;
}

s32 daObjFl_London_c::cleanup_resources() {
    if (m_mesh_collider.is_enabled()) {
        m_mesh_collider.disable();
    }
    g_fl_london_model_file.Release();
    g_fl_london_collision_file.Release();
    return 1;
}

void daObjFl_London_c::update_model_matrix() {
    matrix4_x3_from_rotation_zxy_ext(&m_model.mat4x3, m_angle.x, m_angle.y, m_angle.z);
    m_model.mat4x3.t.x = m_pos.x >> 3;
    m_model.mat4x3.t.y = m_pos.y >> 3;
    m_model.mat4x3.t.z = m_pos.z >> 3;
}

ModelFile g_fl_london_model_file(ASSET_FL_LONDON_BMD);
ClsnFile g_fl_london_collision_file(ASSET_FL_LONDON_KCL);
