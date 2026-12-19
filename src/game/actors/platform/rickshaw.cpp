#pragma defer_codegen off

#include "game/actors/platform/rickshaw.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"

#define OBJ_KURUMA_CLSN_SCALE 0x199

void da_obj_kuruma_c_emit_deleting_destructor(daObjKuruma_c* p)
{
    delete p;
}

void da_obj_kuruma_c_emit_destructor(daObjKuruma_c* p)
{
    p->~daObjKuruma_c();
}

int daObjKuruma_c::cleanup_resources_from(Resources* resources)
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();
    resources->model->Release();
    resources->collision->Release();
    return 1;
}

s32 daObjKuruma_c::Render()
{
    m_model.Render(0);
    return 1;
}

s32 daObjKuruma_c::Behavior()
{
    update_model_pos_and_rot_y();
    if (is_clsn_in_range(0, 0))
        update_clsn_pos_and_rot();
    return 1;
}

int daObjKuruma_c::init_resources_from(Resources* resources)
{
    m_model.set_file(dExtSimpleModel_c::load_file(*resources->model), 1, -1);
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();
    m_mesh_collider.set_file(
            dBgW_Kc::load_file(*resources->collision),
            m_clsn_mat,
            OBJ_KURUMA_CLSN_SCALE,
            m_angle.y,
            *resources->clps
    );
    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_with_velocity);
    return 1;
}
