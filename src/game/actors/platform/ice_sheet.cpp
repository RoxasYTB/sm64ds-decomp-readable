enum DAObjIceBoardAssetId {
    ASSET_OBJ_ICE_BOARD_BMD = 0x0472,
    ASSET_OBJ_ICE_BOARD_KCL = 0x0473
};

#include "game/actors/platform/ice_sheet.h"
#include "game/player/player_actor.h"
#include "audio/sound_player.h"
#include "engine/file/shared_file_ref.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "audio/sound_ids.h"

#define OBJ_ICE_BOARD_CLSN_SCALE 0x199

extern ModelFileRef da_obj_ice_board_c_model_file;
extern CollisionFileRef da_obj_ice_board_c_clsn_file;

extern CLPSBlock g_ice_board_clps;

daObjIceBoard_c* da_obj_ice_board_c_class_init()
{
    return new daObjIceBoard_c();
}

int daObjIceBoard_c::init_resources()
{
    BMDFile* model_file = dExtSimpleModel_c::load_file(da_obj_ice_board_c_model_file);
    m_model.set_file(model_file, 1, -1);
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();

    KCLFile* clsn_file = dBgW_Kc::load_file(da_obj_ice_board_c_clsn_file);
    m_mesh_collider.set_file(clsn_file, m_clsn_mat, OBJ_ICE_BOARD_CLSN_SCALE, m_angle.y, g_ice_board_clps);
    return 1;
}

int daObjIceBoard_c::behavior()
{
    if (!m_mesh_collider.is_enabled())
        m_mesh_collider.enable_for(this);
    return 1;
}

int daObjIceBoard_c::render()
{
    m_model.render(0);
    return 1;
}

int daObjIceBoard_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();

    da_obj_ice_board_c_model_file.release();
    da_obj_ice_board_c_clsn_file.release();
    return 1;
}

void daObjIceBoard_c::on_ground_pounded(dActor_c& other)
{
    if (&other == 0)
        return;
    if (other.create_param != PLAYER_CHAR_WARIO)
        return;
    kill();
}

void daObjIceBoard_c::kill()
{
    Audio::play_bank3(NCS_SE_SCT_BLOCK_BURST, m_cam_space_pos);
    ParticleFx::EffectSystem::new_simple(PTCL_ICE_BREAK_A, m_pos.x, m_pos.y, m_pos.z);
    ParticleFx::EffectSystem::new_simple(PTCL_ICE_BREAK_B, m_pos.x, m_pos.y, m_pos.z);
    ParticleFx::EffectSystem::new_simple(PTCL_ICE_BREAK_C, m_pos.x, m_pos.y, m_pos.z);
    mark_for_destruction();
}

void daObjIceBoard_c::on_hit_by_mega_char(daPly_c& player)
{
    player.inc_mega_kill_count();
    kill();
}

ModelFileRef da_obj_ice_board_c_model_file(ASSET_OBJ_ICE_BOARD_BMD);
CollisionFileRef da_obj_ice_board_c_clsn_file(ASSET_OBJ_ICE_BOARD_KCL);
