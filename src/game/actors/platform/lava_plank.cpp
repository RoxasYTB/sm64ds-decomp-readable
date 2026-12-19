#include "game/actors/platform/lava_plank.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "nitro/fx/fx_trigonometry.h"

struct KCLFile;
struct CLPSBlock;

enum DaObjFlUkiKiCAssetId {
    ASSET_FL_UKI_KI_BMD = 0x0612,
    ASSET_FL_UKI_KI_KCL = 0x0613
};

ModelFileRef floating_floor_lll_big_model_file(ASSET_FL_UKI_KI_BMD);
CollisionFileRef floating_floor_lll_big_clsn_file(ASSET_FL_UKI_KI_KCL);

extern CLPSBlock s_fl_uki_ki_clps_block;

daObjFl_UkiKi_c* da_obj_fl_uki_ki_c_class_init()
{
    return new daObjFl_UkiKi_c();
}

s32 daObjFl_UkiKi_c::init_resources()
{
    m_model.set_file(dExtSimpleModel_c::load_file(floating_floor_lll_big_model_file), 1, -1);
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();

    KCLFile* kcl = dBgW_Kc::load_file(floating_floor_lll_big_clsn_file);
    m_mesh_collider.set_file(kcl, m_clsn_mat, FX32_CONST(1.0), m_angle.y, s_fl_uki_ki_clps_block);

    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_with_velocity);

    m_original_pos_y = m_pos.y;
    m_phase_angle = m_angle.x;
    return 1;
}

s32 daObjFl_UkiKi_c::behavior()
{
    m_pos.y = FX_SinIdx((u16)m_phase_angle >> 4) * 30 + m_original_pos_y;
    m_phase_angle += DEG(5.625);

    update_model_pos_and_rot_y();
    if (is_clsn_in_range(0, 0))
        update_clsn_pos_and_rot();

    return 1;
}

s32 daObjFl_UkiKi_c::render()
{
    m_model.render(0);
    return 1;
}

s32 daObjFl_UkiKi_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();

    floating_floor_lll_big_model_file.release();
    floating_floor_lll_big_clsn_file.release();
    return 1;
}
