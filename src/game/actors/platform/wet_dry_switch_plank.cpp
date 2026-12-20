enum DAObjWcObj04AssetId {
    ASSET_WC_OBJ04_BMD = 0x06d1,
    ASSET_WC_OBJ04_KCL = 0x06d2
};

#include "game/game_common.h"
#include "game/actors/platform/wet_dry_switch_plank.h"
#include "engine/file/shared_file_ref.h"
#include "game/stage/stage_events.h"
#include "engine/math/matrix_stack.h"

#define OBJ_WC_OBJ04_BEHAVIOR_STATE_TIMER_FRAMES_LIMIT 360

#define OBJ_WC_OBJ04_EVENT_ID_PARAM_MASK 0x1f

#define OBJ_WC_OBJ04_CLSN_SCALE 0x199

extern ModelFileRef g_wc_obj04_model_file;
extern CollisionFileRef g_wc_obj04_collision_file;

extern CLPSBlock s_obj_wc_obj04_clps;

daObjWc_Obj04_c* da_obj_wc_obj04_c_class_init()
{
    return new daObjWc_Obj04_c();
}

int daObjWc_Obj04_c::init_resources()
{
    m_model2.set_file(dExtSimpleModel_c::load_file(g_wc_obj04_model_file), 1, -1);
    update_model_matrix();
    update_clsn_matrix();
    {
        KCLFile* kcl = dBgW_Kc::load_file(g_wc_obj04_collision_file);
        m_mesh_collider.set_file(kcl, m_clsn_mat2, OBJ_WC_OBJ04_CLSN_SCALE, m_angle.y, s_obj_wc_obj04_clps);
    }
    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_with_transform);
    m_state = 0;
    m_state_timer = 0;
    m_visible = 0;
    mEventID = (u8)(create_param & OBJ_WC_OBJ04_EVENT_ID_PARAM_MASK);
    return 1;
}

int daObjWc_Obj04_c::behavior()
{
    m_mesh_collider.set_clip_radius(FX32_CONST(256));

    switch (m_state) {
        case 0:
            if (Event::get_bit(mEventID) == 0)
                break;

            m_state++;

            m_state_timer = 0;
            m_visible = 1;

            m_mesh_collider.enable_for(this);
            update_clsn_matrix();
            m_mesh_collider.transform(m_clsn_mat2, m_angle.y);
            break;

        case 1: {
            if (m_state_timer > OBJ_WC_OBJ04_BEHAVIOR_STATE_TIMER_FRAMES_LIMIT) {
                m_visible = m_state_timer & 1;
            }
            m_state_timer++;
            if (Event::get_bit(mEventID) != 0)
                break;
            m_mesh_collider.disable();
            m_state = 0;
            m_visible = 0;
            break;
        }
    }

    return 1;
}

int daObjWc_Obj04_c::render()
{
    if (m_visible != 0) {
        m_model2.render(0);
    }
    return 1;
}

int daObjWc_Obj04_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled()) {
        m_mesh_collider.disable();
    }
    g_wc_obj04_model_file.release();
    g_wc_obj04_collision_file.release();
    return 1;
}

void daObjWc_Obj04_c::update_model_matrix()
{
    matrix4_x3_from_rotation_y(&m_model2.mat4x3, m_angle.y);
    m_model2.mat4x3.t.x = m_pos.x >> 3;
    m_model2.mat4x3.t.y = m_pos.y >> 3;
    m_model2.mat4x3.t.z = m_pos.z >> 3;
}

void daObjWc_Obj04_c::update_clsn_matrix()
{
    matrix4_x3_from_rotation_y(&m_clsn_mat2, m_angle.y);
    m_clsn_mat2.t.x = m_pos.x;
    m_clsn_mat2.t.y = m_pos.y;
    m_clsn_mat2.t.z = m_pos.z;
}

ModelFileRef g_wc_obj04_model_file(ASSET_WC_OBJ04_BMD);
CollisionFileRef g_wc_obj04_collision_file(ASSET_WC_OBJ04_KCL);

extern "C" {
u32 s_wc_obj04_bss_tail[5];
}
