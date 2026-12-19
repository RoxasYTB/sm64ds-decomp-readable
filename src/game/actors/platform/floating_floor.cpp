#pragma defer_codegen off

#include "game/actors/platform/floating_floor.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/file/shared_file_ref.h"
#include "engine/math/calc.h"

#define OBJ_UKIYUKA_BEHAVIOR_REST_TIMER_FRAMES 60

void da_obj_ukiyuka_c_emit_deleting_destructor(daObjUkiyuka_c* p)
{
    delete p;
}

void da_obj_ukiyuka_c_emit_destructor(daObjUkiyuka_c* p)
{
    p->~daObjUkiyuka_c();
}

int daObjUkiyuka_c::cleanup_resources_from(ResourceSet* resources)
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();
    resources->model->release();
    resources->collision->release();
    return 1;
}

s32 daObjUkiyuka_c::render()
{
    m_model.render(0);
    return 1;
}

s32 daObjUkiyuka_c::behavior()
{
    if (dec_if_above0_short(&m_rest_timer) != 0) {
        is_clsn_in_range(0, 0);
        return 1;
    }
    m_bob_phase += DEG(1.40625);
    {
        s16 phase = m_bob_phase;
        m_pos.y -= FX_MUL(m_bob_amplitude, FX_SinIdx((u16)phase >> 4));
    }
    {
        int d = m_pos.y - m_rest_y;
        if (d < 0)
            d = -d;
        if (d == 0)
            m_rest_timer = OBJ_UKIYUKA_BEHAVIOR_REST_TIMER_FRAMES;
    }
    update_model_pos_and_rot_y();
    if (is_clsn_in_range(0, 0) != 0)
        update_clsn_pos_and_rot();
    return 1;
}

int daObjUkiyuka_c::init_resources_from(ResourceSet* resources, int bob_amplitude)
{
    m_model.set_file(dExtSimpleModel_c::load_file(*resources->model), 1, -1);
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();
    m_mesh_collider.set_file(
            dBgW_Kc::load_file(*resources->collision),
            m_clsn_mat,
            FX32_CONST(1.0),
            m_angle.y,
            *resources->clps
    );
    m_rest_y = m_pos.y;
    m_bob_amplitude = bob_amplitude;
    return 1;
}
