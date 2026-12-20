enum DaObjEwmIceBlockCAssetId {
    ASSET_EWM_ICE_BROCK_BMD = 0x05ed,
    ASSET_EWM_ICE_BROCK_KCL = 0x05ee
};

#include "game/game_decls.h"
#include "game/actors/platform/big_moving_ice_block.h"
#include "engine/file/shared_file_ref.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/calc.h"

#define OBJ_EWM_ICE_BLOCK_PARAM_PATH_ID_MASK 0xff

#define OBJ_EWM_ICE_BLOCK_CLSN_SCALE 0x199

struct EwmIceFileTable {
    SharedFileRef* model;
    SharedFileRef* collision;
    CLPSBlock* clps;
};
extern EwmIceFileTable s_ewm_ice_block_files;
extern "C" {
extern void hold_d_a_obj_ewm_ice_block(
        dBgW_KcMbg* self, void* kcl, const Mat4x3* mtx, int scale, short angle, void* clps
);
}

#pragma defer_codegen off

daObjEwmIceBlock_c::~daObjEwmIceBlock_c()
{ }

int daObjEwmIceBlock_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();
    s_ewm_ice_block_files.model->release();
    s_ewm_ice_block_files.collision->release();
    return 1;
}

int daObjEwmIceBlock_c::render()
{
    m_model.render((const FxVec3*)0);
    return 1;
}

int daObjEwmIceBlock_c::behavior()
{
    FxVec3 prev;
    FxVec3 node;
    FxVec3 diff;
    FxVec3 scaled1;
    FxVec3 scaled2;
    int looped;
    int delta;
    int len;

    m_horz_speed = FX32_CONST(10);
    delta = m_path_node_idx - m_path_dir;
    looped = 0;

    if (m_path.is_looping()) {
        if (m_path_dir > 0) {
            if (delta < 0)
                delta = (int)m_path.count_points() - 1;
        } else {
            if (delta >= (int)m_path.count_points())
                delta = 0;
        }
        m_path.get_node(node, delta);
    } else {
        if (delta < 0 || delta >= (int)m_path.count_points()) {
            node.x = m_pos.x;
            node.y = m_pos.y;
            node.z = m_pos.z;
        } else {
            m_path.get_node(node, delta);
        }
    }

    m_path.get_node(prev, m_path_node_idx);
    vec3_sub(&diff, &m_pos, &prev);
    len = VEC_Mag(&diff);
    if (len == 0 || len <= m_horz_speed) {
        int q = FX_Div(m_horz_speed, len);
        vec3_mul_scalar(&scaled1, &diff, q);
        VEC_Subtract(&m_pos, &scaled1, &m_pos);
        looped = 1;
    } else {
        int q = FX_Div(m_horz_speed, len);
        vec3_mul_scalar(&scaled2, &diff, q);
        VEC_Subtract(&m_pos, &scaled2, &m_pos);
    }

    if (looped) {
        m_path_node_idx += m_path_dir;
        if (m_path_node_idx < 0) {
            if (m_path.is_looping())
                m_path_node_idx = (int)m_path.count_points() - 1;
            else {
                m_path_dir = 1;
                m_path_node_idx += m_path_dir * 2;
            }
        }
        if (m_path_node_idx >= (int)m_path.count_points()) {
            if (m_path.is_looping())
                m_path_node_idx = 0;
            else {
                m_path_dir = -1;
                m_path_node_idx += m_path_dir * 2;
            }
        }
    }

    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();
    is_clsn_in_range(FX32_CONST(1500), 0);
    return 1;
}

int daObjEwmIceBlock_c::init_resources()
{
    m_model.set_file(dExtSimpleModel_c::load_file(*s_ewm_ice_block_files.model), 1, -1);
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();
    m_mesh_collider.set_file(
            dBgW_Kc::load_file(*s_ewm_ice_block_files.collision),
            m_clsn_mat,
            OBJ_EWM_ICE_BLOCK_CLSN_SCALE,
            m_angle.y,
            *s_ewm_ice_block_files.clps
    );
    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_with_transform);
    m_path.from_id(create_param & OBJ_EWM_ICE_BLOCK_PARAM_PATH_ID_MASK);
    m_path_dir = 1;
    m_horz_speed = FX32_CONST(10);
    return 1;
}

daObjEwmIceBlock_c* da_obj_ewm_ice_block_c_class_init()
{
    return new daObjEwmIceBlock_c();
}

ModelFileRef g_ewm_ice_brock_model_file(ASSET_EWM_ICE_BROCK_BMD);
CollisionFileRef g_ewm_ice_brock_collision_file(ASSET_EWM_ICE_BROCK_KCL);

extern CLPSBlock s_ewm_ice_block_clps_block;

EwmIceFileTable s_ewm_ice_block_files = {
    &g_ewm_ice_brock_model_file,
    &g_ewm_ice_brock_collision_file,
    &s_ewm_ice_block_clps_block,
};

extern "C" {
u32 s_ewm_ice_block_bss_tail[6];
}
