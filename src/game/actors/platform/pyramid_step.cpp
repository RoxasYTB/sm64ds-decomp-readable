enum DaObjDpBrockCAssetId {
    ASSET_DP_BROCK_BMD = 0x05df,
    ASSET_DP_BROCK_KCL = 0x05e0
};

#include "engine/collision/surface_params.h"
#include "game/actor/spawn_params.h"
#include "game/actors/platform/pyramid_step.h"
#include "engine/file/shared_file_ref.h"
#include "engine/math/matrix_stack.h"

#define DP_BROCK_PARAM_PHASE_MASK 3
#define DP_BROCK_PHASE_TOP 0
#define DP_BROCK_PHASE_HALFWAY 1
#define DP_BROCK_PHASE_BOTTOM 2

extern ModelFileRef g_dp_brock_model_file;
extern CollisionFileRef g_dp_brock_collision_file;

extern CLPSBlock s_obj_dp_brock_clps;

enum {
    SINKING = 0,
    RISING = 1,
    FRAMES_PER_STATE = 100,
    VERT_STEP = 0x5000,
    HALF_DROP = 0xfa000,
    FULL_DROP = 0x1f4000
};

daObjDpBrock_c* da_obj_dp_brock_c_class_init()
{
    return new daObjDpBrock_c();
}

extern "C" SpawnInfo<daObjDpBrock_c> g_profile_dp_brock = {
    da_obj_dp_brock_c_class_init, 0x0057, 0x00f6, 0x00000002, 0x000fa000, 0x001f4000, 0x01900000, 0x00c80000,
};

int daObjDpBrock_c::init_resources()
{
    m_step_model.set_file(dExtSimpleModel_c::load_file(g_dp_brock_model_file), 1, -1);
    update_step_model_pos_and_rot_y();
    update_step_clsn_pos_and_rot();
    m_mesh_collider.set_file(
            dBgW_Kc::load_file(g_dp_brock_collision_file),
            m_clsn_mat2,
            FX32_CONST(1.0),
            m_angle.y,
            s_obj_dp_brock_clps
    );
    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_with_transform);

    int phase = create_param & DP_BROCK_PARAM_PHASE_MASK;
    m_speed.y = -VERT_STEP;
    m_state = SINKING;
    m_state_timer = 0;
    switch (phase) {
        case DP_BROCK_PHASE_TOP:
            break;
        case DP_BROCK_PHASE_HALFWAY:
            m_pos.y -= HALF_DROP;
            m_state_timer += FRAMES_PER_STATE / 2;
            break;
        case DP_BROCK_PHASE_BOTTOM:
            m_pos.y -= FULL_DROP;
            m_state = RISING;
            m_speed.y = VERT_STEP;
            break;
    }
    return 1;
}

int daObjDpBrock_c::behavior()
{
    switch (m_state) {
        case SINKING:
            if (m_state_timer == FRAMES_PER_STATE) {
                m_state = RISING;
                m_speed.y = VERT_STEP;
                m_state_timer = 0;
            }
            break;
        case RISING:
            if (m_state_timer == FRAMES_PER_STATE) {
                m_state = SINKING;
                m_speed.y = -VERT_STEP;
                m_state_timer = 0;
            }
            break;
    }
    m_state_timer++;
    m_pos.y += m_speed.y;
    update_step_model_pos_and_rot_y();
    if (is_clsn_in_range(0, 0))
        update_step_clsn_pos_and_rot();
    return 1;
}

int daObjDpBrock_c::render()
{
    m_step_model.render(0);
    return 1;
}

int daObjDpBrock_c::cleanup_resources()
{
    m_mesh_collider.disable();
    g_dp_brock_model_file.release();
    g_dp_brock_collision_file.release();
    return 1;
}

void daObjDpBrock_c::update_step_model_pos_and_rot_y()
{
    matrix4_x3_from_rotation_y(&m_step_model.mat4x3, m_angle.y);
    m_step_model.mat4x3.t.x = m_pos.x >> 3;
    m_step_model.mat4x3.t.y = m_pos.y >> 3;
    m_step_model.mat4x3.t.z = m_pos.z >> 3;
}

void daObjDpBrock_c::update_step_clsn_pos_and_rot()
{
    matrix4_x3_from_rotation_y(&m_clsn_mat2, m_angle.y);
    m_clsn_mat2.t.x = m_pos.x;
    m_clsn_mat2.t.y = m_pos.y;
    m_clsn_mat2.t.z = m_pos.z;
    m_mesh_collider.transform(m_clsn_mat2, m_angle.y);
}

ModelFileRef g_dp_brock_model_file(ASSET_DP_BROCK_BMD);
CollisionFileRef g_dp_brock_collision_file(ASSET_DP_BROCK_KCL);
