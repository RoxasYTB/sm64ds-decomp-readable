#pragma defer_codegen off

#include "game/actors/platform/turntable.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"

#include "engine/file/resource_spec.h"

#define OBJ_KAITENDAI_CLSN_SCALE 0x199

void da_obj_kaitendai_c_emit_deleting_destructor(daObjKaitendai_c* p)
{
    delete p;
}

void da_obj_kaitendai_c_emit_destructor(daObjKaitendai_c* p)
{
    p->~daObjKaitendai_c();
}

int daObjKaitendai_c::cleanup_resources_from(ResourceDescriptor* descriptor)
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();
    descriptor->model->release();
    descriptor->collision->release();
    return 1;
}

s32 daObjKaitendai_c::render()
{
    m_model.render(0);
    return 1;
}

s32 daObjKaitendai_c::behavior()
{
    m_prev_angle.y += m_prev_angle.z;
    m_angle.y = m_prev_angle.y;
    update_model_pos_and_rot_y();
    if (is_clsn_in_range_on_screen(0, 0))
        update_clsn_pos_and_rot();
    return 1;
}

int daObjKaitendai_c::init_resources_from(ResourceDescriptor* descriptor, s16 angle)
{
    s16 y;

    m_model.set_file(dExtSimpleModel_c::load_file(*descriptor->model), 1, -1);
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();
    m_mesh_collider.set_file(
            dBgW_Kc::load_file(*descriptor->collision),
            m_clsn_mat,
            OBJ_KAITENDAI_CLSN_SCALE,
            m_angle.y,
            *descriptor->clps
    );
    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_and_angs);
    m_prev_angle.z = angle;
    y = m_angle.z;
    if (y != 0) {
        m_prev_angle.z = y;
        m_angle.z = 0;
    }
    return 1;
}
