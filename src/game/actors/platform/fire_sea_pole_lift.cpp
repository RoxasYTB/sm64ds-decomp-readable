enum DAObjKm2AmiBouAssetId {
    ASSET_KM2_AMI_BOU_BMD = 0x065d,
    ASSET_KM2_AMI_BOU_KCL = 0x065e
};

#include "game/actors/platform/fire_sea_pole_lift.h"
#include "game/actor/spawn_params.h"
#include "engine/file/shared_file_ref.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"

enum {
    UNSET_PARAM = 0xffff,
    LOWERED_Y = 0x12c000,
    RISE_AMP = 0x7000,
    FALL_AMP = 0x3000,
    PHASE_STEP = 0x100,
    MESH_SCALE = 0x199,
    CYLINDER_RADIUS = 0x35555,
    CYLINDER_HEIGHT = 0x258000,
    CLSN_FLAGS = 0x0280000c,
    ON_SCREEN_RANGE = 0x400000
};

extern CollisionFileRef g_km2_ami_bou_collision_file;
extern ModelFileRef g_km2_ami_bou_model_file;
extern CLPSBlock s_obj_km2_ami_bou_clps;

daObjKm2_Ami_Bou_c* da_obj_km2_ami_bou_c_class_init()
{
    return new daObjKm2_Ami_Bou_c();
}

extern "C" SpawnInfo<daObjKm2_Ami_Bou_c> g_profile_km2_ami_bou
        = { da_obj_km2_ami_bou_c_class_init, 0x008e, 0x00d5, 2, 0x00100000, 0x00300000, 0x01000000, 0 };

s32 daObjKm2_Ami_Bou_c::init_resources()
{
    m_model.set_file(dExtSimpleModel_c::load_file(g_km2_ami_bou_model_file), 1, -1);
    if (create_param != UNSET_PARAM)
        m_pos.y -= LOWERED_Y;
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();

    KCLFile* kcl = dBgW_Kc::load_file(g_km2_ami_bou_collision_file);
    m_mesh_collider.set_file(kcl, m_clsn_mat, MESH_SCALE, m_angle.y, s_obj_km2_ami_bou_clps);
    md_cc_ac_c.init(this, CYLINDER_RADIUS, CYLINDER_HEIGHT, CLSN_FLAGS, 0);
    return 1;
}

s32 daObjKm2_Ami_Bou_c::behavior()
{
    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
    if (create_param != UNSET_PARAM)
        m_pos.y += FX_MUL(FX_SinIdx((u16)m_height_ang >> 4), RISE_AMP);
    else
        m_pos.y -= FX_MUL(FX_SinIdx((u16)m_height_ang >> 4), FALL_AMP);
    m_height_ang += PHASE_STEP;
    update_model_pos_and_rot_y();
    if (is_clsn_in_range_on_screen(ON_SCREEN_RANGE, 0))
        update_clsn_pos_and_rot();
    return 1;
}

s32 daObjKm2_Ami_Bou_c::render()
{
    m_model.render(0);
    return 1;
}

s32 daObjKm2_Ami_Bou_c::cleanup_resources()
{
    m_mesh_collider.disable();
    g_km2_ami_bou_model_file.release();
    g_km2_ami_bou_collision_file.release();
    return 1;
}

ModelFileRef g_km2_ami_bou_model_file(ASSET_KM2_AMI_BOU_BMD);
CollisionFileRef g_km2_ami_bou_collision_file(ASSET_KM2_AMI_BOU_KCL);
