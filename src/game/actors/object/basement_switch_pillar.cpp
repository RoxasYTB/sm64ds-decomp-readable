enum DAObjC0SwitchAssetId {
    ASSET_C0_SWITCH_BMD = 0x05a9,
    ASSET_C0_SWITCH_KCL = 0x05aa
};

#include "engine/collision/surface_params.h"
#include "game/actors/object/basement_switch_pillar.h"
#include "engine/file/shared_file_ref.h"
#include "engine/save/save_section.h"

#define OBJ_C0_SWITCH_CLSN_SCALE 0x199

enum DAObjC0SwitchActorId {
    ACTOR_C0_SWITCH = 34,
};

extern ModelFileRef g_c0_switch_model_file;
extern CollisionFileRef g_c0_switch_collision_file;

extern CLPSBlock s_obj_c0_switch_clps;

daObjC0_Switch_c* da_obj_c0_switch_c_class_init()
{
    return new daObjC0_Switch_c();
}

int daObjC0_Switch_c::init_resources()
{
    BMDFile* mdl = dExtSimpleModel_c::load_file(g_c0_switch_model_file);
    m_model.set_file(mdl, 1, -1);
    if (g_save_block.file.event_flags & FILE_EVENT_BASEMENT_WATER_DRAINED) {
        m_pos.y -= FX32_CONST(100);
        m_pressed = 1;
    }
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();
    KCLFile* kcl = dBgW_Kc::load_file(g_c0_switch_collision_file);
    m_mesh_collider.set_file(kcl, m_clsn_mat, OBJ_C0_SWITCH_CLSN_SCALE, m_angle.y, s_obj_c0_switch_clps);
    return 1;
}

s32 daObjC0_Switch_c::behavior()
{
    is_clsn_in_range(0, 0);
    return 1;
}

s32 daObjC0_Switch_c::render()
{
    m_model.render(0);
    return 1;
}

s32 daObjC0_Switch_c::cleanup_resources()
{
    m_mesh_collider.disable();
    g_c0_switch_model_file.release();
    g_c0_switch_collision_file.release();
    return 1;
}

void daObjC0_Switch_c::on_ground_pounded(dActor_c& other)
{
    if (m_pressed)
        return;
    m_pos.y -= FX32_CONST(100);
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();
    m_pressed = 1;
    for (dActor_c* p = dActor_c::find_with_actor_id(ACTOR_C0_SWITCH, 0); p != 0;
         p = dActor_c::find_with_actor_id(ACTOR_C0_SWITCH, p)) {
        if (p != this) {
            if (((daObjC0_Switch_c*)p)->m_pressed) {
                g_save_block.file.event_flags |= FILE_EVENT_BASEMENT_WATER_DRAINED;
            }
            return;
        }
    }
}

ModelFileRef g_c0_switch_model_file(ASSET_C0_SWITCH_BMD);
CollisionFileRef g_c0_switch_collision_file(ASSET_C0_SWITCH_KCL);
