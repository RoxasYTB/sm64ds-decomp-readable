enum DAObjWanwanShutterAssetId {
    ASSET_B_WAN_SHUTTER_BMD = 0x05a7,
    ASSET_B_WAN_SHUTTER_KCL = 0x05a8
};

#include "game/actors/object/chain_chomp_fence.h"
#include "audio/sound_player.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_ids.h"

extern ModelFileRef g_b_wan_shutter_model_file;
extern CollisionFileRef g_b_wan_shutter_collision_file;
extern CLPSBlock s_wanwan_shutter_clps_block;

daObjWanwanShutter_c* da_obj_wanwan_shutter_c_class_init(void)
{
    return new daObjWanwanShutter_c();
}

int daObjWanwanShutter_c::init_resources()
{
    m_model.set_file(dExtSimpleModel_c::load_file(g_b_wan_shutter_model_file), 1, -1);
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();
    {
        KCLFile* kcl = dBgW_Kc::load_file(g_b_wan_shutter_collision_file);
        m_mesh_collider.set_file(kcl, m_clsn_mat, FX32_CONST(1.0), m_angle.y, s_wanwan_shutter_clps_block);
    }
    return 1;
}

int daObjWanwanShutter_c::behavior()
{
    if (m_disabled != 0)
        return 1;
    is_clsn_in_range(0, 0);
    return 1;
}

int daObjWanwanShutter_c::render()
{
    if (m_disabled != 0)
        return 1;
    m_model.render(0);
    return 1;
}

int daObjWanwanShutter_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();
    g_b_wan_shutter_model_file.release();
    g_b_wan_shutter_collision_file.release();
    return 1;
}

void daObjWanwanShutter_c::smash_apart()
{
    FxVec3 v[2];
    Audio::play_bank3(NCS_SE_SCT_WALLCRASH, m_cam_space_pos);
    {
        int ty = m_pos.y;
        int tz = m_pos.z;
        int tx = m_pos.x;
        v[0].x = tx;
        v[0].y = ty + FX32_CONST(300);
        v[0].z = tz;
    }
    ParticleFx::EffectSystem::new_simple(PTCL_CHOMP_GATE_BREAK, v[0].x, v[0].y, v[0].z);
    v[1].x = v[0].x;
    v[1].y = v[0].y;
    v[1].z = v[0].z;
    poof_dust_at(v[1]);
    m_disabled = 1;
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();
}

ModelFileRef g_b_wan_shutter_model_file(ASSET_B_WAN_SHUTTER_BMD);
CollisionFileRef g_b_wan_shutter_collision_file(ASSET_B_WAN_SHUTTER_KCL);
