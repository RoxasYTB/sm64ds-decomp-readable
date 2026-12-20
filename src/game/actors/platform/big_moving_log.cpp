enum DAObjEmmLogAssetId {
    ASSET_EMM_LOG_BMD = 0x05e3,
    ASSET_EMM_LOG_KCL = 0x05e4
};

#include "game/actors/platform/big_moving_log.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"

#define OBJ_EMM_LOG_AMPLITUDE_PARAM_MASK 0xff
#define OBJ_EMM_LOG_AMPLITUDE_UNSET 0xff
#define OBJ_EMM_LOG_BOB_PHASE_STEP DEG(2.8125)

struct DaObjEmmLogCResources {
    SharedFileRef* model;
    SharedFileRef* collision;
    CLPSBlock* clps;
};

extern DaObjEmmLogCResources s_emm_log_resources;

daObjEmmLog_c* da_obj_emm_log_c_class_init()
{
    return new daObjEmmLog_c();
}

s32 daObjEmmLog_c::init_resources()
{
    m_model.set_file(dExtSimpleModel_c::load_file(*s_emm_log_resources.model), 1, -1);
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();

    m_mesh_collider.set_file(
            dBgW_Kc::load_file(*s_emm_log_resources.collision),
            m_clsn_mat,
            FX32_ONE,
            m_angle.y,
            *s_emm_log_resources.clps
    );

    m_base_pos_y = m_pos.y;
    u8 amplitude = create_param & OBJ_EMM_LOG_AMPLITUDE_PARAM_MASK;
    if (amplitude == OBJ_EMM_LOG_AMPLITUDE_UNSET || create_param == 0)
        m_bob_amplitude = FX32_CONST(100);
    else
        m_bob_amplitude = amplitude * FX32_CONST(10);

    m_bob_phase = m_angle.x;
    return 1;
}

s32 daObjEmmLog_c::behavior()
{
    m_mesh_collider.set_clip_radius(FX32_CONST(1536));

    int s = FX_SinIdx((u16)m_bob_phase >> 4);
    int m = FX_MUL(m_bob_amplitude, s);
    m_pos.y = m_base_pos_y + m;

    m_bob_phase += OBJ_EMM_LOG_BOB_PHASE_STEP;

    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();
    is_clsn_in_range(FX32_CONST(1536), 0);
    return 1;
}

s32 daObjEmmLog_c::render()
{
    m_model.render(0);
    return 1;
}

s32 daObjEmmLog_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();
    s_emm_log_resources.model->release();
    s_emm_log_resources.collision->release();
    return 1;
}

ModelFileRef g_emm_log_model_file(ASSET_EMM_LOG_BMD);
CollisionFileRef g_emm_log_collision_file(ASSET_EMM_LOG_KCL);

extern CLPSBlock s_emm_log_clps_block;

DaObjEmmLogCResources s_emm_log_resources = {
    &g_emm_log_model_file,
    &g_emm_log_collision_file,
    &s_emm_log_clps_block,
};
