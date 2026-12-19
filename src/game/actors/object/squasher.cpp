enum DAObjFmBattanAssetId {
    ASSET_FM_BATTAN_BMD = 0x0616,
    ASSET_FM_BATTAN_KCL = 0x0617
};

#include "game/actors/object/squasher.h"
#include "game/actor/spawn_params.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"

#define OBJ_FM_BATTAN_BEHAVIOR_STATE_TIMER_FRAMES_LIMIT 60
#define BATTAN_STATE_WAIT_PLAYER 0
#define BATTAN_STATE_TIP_DOWN 1
#define BATTAN_STATE_LIE 2
#define BATTAN_STATE_RISE 3
#define BATTAN_STATE_WAIT_RESET 4
#define OBJ_FM_BATTAN_DOWN_ACCEL 0x40
#define OBJ_FM_BATTAN_RISE_SPEED 0x80
#define OBJ_FM_BATTAN_DUST_OFFSET FX32_CONST(400)

#define OBJ_FM_BATTAN_SHADOW_ALPHA 15

extern CLPSBlock s_fm_battan_clps_block;

ModelFileRef g_fm_battan_model_file(ASSET_FM_BATTAN_BMD);
CollisionFileRef g_fm_battan_collision_file(ASSET_FM_BATTAN_KCL);

daObjFm_Battan_c* da_obj_fm_battan_c_class_init()
{
    return new daObjFm_Battan_c();
}

extern "C" SpawnInfo<daObjFm_Battan_c> g_profile_fm_battan = {
    da_obj_fm_battan_c_class_init, 0x0054, 0x0124, 0x02000000, 0, 0x00500000, 0x01000000, 0x01000000
};

int daObjFm_Battan_c::init_resources()
{
    m_model.set_file(dExtSimpleModel_c::load_file(g_fm_battan_model_file), 1, -1);
    m_shadow_model.init_cuboid();
    update_model_transform();
    update_clsn_pos_and_rot();

    KCLFile* file = dBgW_Kc::load_file(g_fm_battan_collision_file);
    m_mesh_collider.set_file(file, m_clsn_mat, FX32_CONST(1.0), m_angle.y, s_fm_battan_clps_block);
    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_with_transform);
    m_mesh_collider.enable_for(this);

    m_ang_vel_x = 0;
    m_state_timer = 0;
    m_state = 0;
    return 1;
}

int daObjFm_Battan_c::behavior()
{
    switch (m_state) {
        case BATTAN_STATE_WAIT_PLAYER:
            if (dist_to_c_player() < FX32_CONST(1000)) {
                m_state++;
                Audio::play_bank3(NCS_SE_SCT_WALL_DOWN, m_cam_space_pos);
            }
            break;

        case BATTAN_STATE_TIP_DOWN:
            m_ang_vel_x -= OBJ_FM_BATTAN_DOWN_ACCEL;
            if (m_ang_vel_x <= -FX32_CONST(1.0))
                m_ang_vel_x = -DEG(22.5);
            m_angle.x += m_ang_vel_x;
            if (m_angle.x <= -DEG(90)) {
                FxVec3 offset;
                FxVec3 pos;
                FxVec3 dust_pos;

                m_angle.x = -DEG(90);
                m_ang_vel_x = 0;
                m_state_timer = 0;

                pos = m_pos;
                earthquake(pos, FX32_CONST(16384));
                Audio::play_bank3(NCS_SE_SCT_WALL_HIT, m_cam_space_pos);

                offset.x = FX_MUL(FX_SinIdx((u16)m_angle.y >> 4), -OBJ_FM_BATTAN_DUST_OFFSET);
                offset.z = FX_MUL(FX_CosIdx((u16)m_angle.y >> 4), -OBJ_FM_BATTAN_DUST_OFFSET);
                VEC_Add(&offset, &m_pos, &offset);

                dust_pos.x = offset.x;
                dust_pos.y = offset.y;
                dust_pos.z = offset.z;
                spawn_boss_landing_dust(&dust_pos, 1);
                m_state++;
            }
            break;

        case BATTAN_STATE_LIE:
            if (m_state_timer >= OBJ_FM_BATTAN_BEHAVIOR_STATE_TIMER_FRAMES_LIMIT) {
                m_ang_vel_x = OBJ_FM_BATTAN_RISE_SPEED;
                m_state++;
                Audio::play_bank3(NCS_SE_SCT_WALL_UP, m_cam_space_pos);
            } else {
                m_state_timer++;
            }
            break;

        case BATTAN_STATE_RISE:
            m_angle.x += m_ang_vel_x;
            if (m_angle.x >= 0) {
                m_ang_vel_x = 0;
                m_angle.x = 0;
                m_state_timer = 0;
                m_state++;
            }
            break;

        case BATTAN_STATE_WAIT_RESET:
            if (m_state_timer >= OBJ_FM_BATTAN_BEHAVIOR_STATE_TIMER_FRAMES_LIMIT)
                m_state = 0;
            else
                m_state_timer++;
            break;
    }

    update_model_transform();
    update_clsn_pos_and_rot();
    update_shadow();
    return 1;
}

int daObjFm_Battan_c::render()
{
    m_model.render(0);
    return 1;
}

int daObjFm_Battan_c::cleanup_resources()
{
    m_mesh_collider.disable();
    g_fm_battan_model_file.release();
    g_fm_battan_collision_file.release();
    return 1;
}

void daObjFm_Battan_c::update_model_transform()
{
    matrix4_x3_from_rotation_xyz_ext(&m_model.mat4x3, m_angle.x, m_angle.y, m_angle.z);
    m_model.mat4x3.t.x = m_pos.x >> 3;
    m_model.mat4x3.t.y = m_pos.y >> 3;
    m_model.mat4x3.t.z = m_pos.z >> 3;
}

void daObjFm_Battan_c::update_shadow()
{
    int table_index = (u16)m_angle.x >> 4;
    int sinX = FX_SinIdx(table_index);
    int depth = FX_MUL(sinX, FX32_CONST(1180));

    matrix4_x3_from_rotation_y(&m_shadow_mat, m_angle.y);
    m_shadow_mat.t.x = m_pos.x >> 3;
    m_shadow_mat.t.y = m_pos.y >> 3;
    m_shadow_mat.t.z = m_pos.z >> 3;
    drop_shadow_scale_xyz(
            m_shadow_model, m_shadow_mat, FX32_CONST(600), FX32_CONST(50), -depth, OBJ_FM_BATTAN_SHADOW_ALPHA
    );
}
