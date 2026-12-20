enum DaObjEmmYukaCAssetId {
    ASSET_EMM_YUKA_BMD = 0x05e5,
    ASSET_EMM_YUKA_KCL = 0x05e6
};

#include "game/game_decls.h"
#include "game/actors/platform/square_path_lift.h"
#include "engine/file/shared_file_ref.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/calc.h"

#define OBJ_EMM_YUKA_PARAM_PATH_ID_MASK 0xff

#define OBJ_EMM_YUKA_CLSN_SCALE 0x199

struct CLPSBlock;

struct EmmYukaFiles {
    SharedFileRef* model;
    SharedFileRef* collision;
    CLPSBlock* clps;
};

extern "C" {
extern EmmYukaFiles s_emm_yuka_resources;
extern void hold_d_a_obj_emm_yuka(
        dBgW_KcMbg* self, KCLFile* kcl, const Mat4x3* mtx, int scale, s16 angle_y, CLPSBlock* clps
);
}

#pragma defer_codegen off

daObjEmmYuka_c::~daObjEmmYuka_c()
{ }

int daObjEmmYuka_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();
    s_emm_yuka_resources.model->release();
    s_emm_yuka_resources.collision->release();
    return 1;
}

int daObjEmmYuka_c::render()
{
    m_model.render(0);
    return 1;
}

int daObjEmmYuka_c::behavior()
{
    FxVec3 prev, node, diff, scaled1, scaled2;
    int looped;
    int delta;
    int len;

    m_horz_speed = FX32_CONST(10);
    delta = m_node_index - m_path_dir;
    looped = 0;
    if (m_path.is_looping()) {
        if (m_path_dir > 0) {
            if (delta < 0)
                delta = m_path.count_points() - 1;
        } else if (delta >= (int)m_path.count_points()) {
            delta = 0;
        }
        m_path.get_node(node, delta);
    } else if (delta < 0 || delta >= (int)m_path.count_points()) {
        node = m_pos;
    } else {
        m_path.get_node(node, delta);
    }
    m_path.get_node(prev, m_node_index);
    vec3_sub(&diff, &m_pos, &prev);
    len = VEC_Mag(&diff);
    if (len == 0 || len <= m_horz_speed) {
        vec3_mul_scalar(&scaled1, &diff, FX_Div(m_horz_speed, len));
        VEC_Subtract(&m_pos, &scaled1, &m_pos);
        looped = 1;
    } else {
        vec3_mul_scalar(&scaled2, &diff, FX_Div(m_horz_speed, len));
        VEC_Subtract(&m_pos, &scaled2, &m_pos);
    }
    if (looped) {
        m_node_index += m_path_dir;
        if (m_node_index < 0) {
            if (m_path.is_looping())
                m_node_index = (int)m_path.count_points() - 1;
            else {
                m_path_dir = 1;
                m_node_index += m_path_dir * 2;
            }
        }
        if (m_node_index >= (int)m_path.count_points()) {
            if (m_path.is_looping())
                m_node_index = 0;
            else {
                m_path_dir = -1;
                m_node_index += m_path_dir * 2;
            }
        }
    }
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();
    is_clsn_in_range(FX32_CONST(800), 0);
    return 1;
}

int daObjEmmYuka_c::init_resources()
{
    m_model.set_file(dExtSimpleModel_c::load_file(*s_emm_yuka_resources.model), 1, -1);
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();
    m_mesh_collider.set_file(
            dBgW_Kc::load_file(*s_emm_yuka_resources.collision),
            m_clsn_mat,
            OBJ_EMM_YUKA_CLSN_SCALE,
            m_angle.y,
            *(s_emm_yuka_resources.clps)
    );
    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_with_transform);
    m_path.from_id(create_param & OBJ_EMM_YUKA_PARAM_PATH_ID_MASK);
    m_path_dir = 1;
    m_horz_speed = FX32_CONST(10);
    return 1;
}

daObjEmmYuka_c* da_obj_emm_yuka_c_class_init()
{
    return new daObjEmmYuka_c();
}

ModelFileRef g_emm_yuka_model_file(ASSET_EMM_YUKA_BMD);
CollisionFileRef g_emm_yuka_collision_file(ASSET_EMM_YUKA_KCL);

extern CLPSBlock s_emm_yuka_clps_block;

EmmYukaFiles s_emm_yuka_resources = {
    &g_emm_yuka_model_file,
    &g_emm_yuka_collision_file,
    &s_emm_yuka_clps_block,
};
