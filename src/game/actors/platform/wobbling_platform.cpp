#pragma defer_codegen off

#include "game/actors/platform/wobbling_platform.h"
#include "engine/file/shared_file_ref.h"
#include "engine/math/calc.h"
#include "engine/math/quaternion_ops.h"

#include "engine/file/resource_spec.h"
#include "engine/math/matrix_stack.h"

#define OBJ_GURAGURA_TILT_TOWARD_SETTLE_DELAY_FRAMES 10

#define OBJ_GURAGURA_POS_SHIFT 3
#define OBJ_GURAGURA_TILT_SLERP 0x199

#define MFLAG_OFF_SCREEN 0x8

extern Quaternion g_identity_quaternion;

static inline int is_off_screen(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_OFF_SCREEN) != 0;
}

void da_obj_guragura_c_emit_deleting_destructor(daObjGuragura_c* p)
{
    delete p;
}

void da_obj_guragura_c_emit_destructor(daObjGuragura_c* p)
{
    p->~daObjGuragura_c();
}

void daObjGuragura_c::update_model_matrix()
{
    Matrix4x3 q;
    Vector3 v;
    matrix4_x3_from_quaternion(reinterpret_cast<const Quaternion*>(m_tilt), &q);
    vec3_asr(&v, &m_pos, OBJ_GURAGURA_POS_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, v.x, v.y, v.z);
    MTX_Concat43(&q, &g_scratch_mtx, &g_scratch_mtx);
    matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, m_angle.y);
    m_model.mat4x3 = g_scratch_mtx;
}

s32 daObjGuragura_c::cleanup_resources_from(ResourceDescriptor* descriptor)
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();
    descriptor->model->release();
    descriptor->collision->release();
    return 1;
}

s32 daObjGuragura_c::render()
{
    m_model.render(0);
    return 1;
}

s32 daObjGuragura_c::behavior()
{
    if (is_off_screen(this)) {
        if (m_mesh_collider.is_enabled()) {
            m_mesh_collider.disable();
        }
        return 1;
    }
    if (dec_if_above0_byte(&m_settle_delay) == 0) {
        m_tilt_target[0] = g_identity_quaternion.x;
        m_tilt_target[1] = g_identity_quaternion.y;
        m_tilt_target[2] = g_identity_quaternion.z;
        m_tilt_target[3] = g_identity_quaternion.w;
    }
    quaternion_s_lerp(m_tilt, m_tilt_target, OBJ_GURAGURA_TILT_SLERP, m_tilt);
    update_model_matrix();
    if (is_clsn_in_range(0, 0)) {
        update_clsn_pos_and_rot();
    }
    m_bumped = 0;
    return 1;
}

s32 daObjGuragura_c::init_resources_from(ResourceDescriptor* descriptor)
{
    m_model.set_file(dExtSimpleModel_c::load_file(*descriptor->model), 1, -1);
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();
    m_mesh_collider.set_file(
            dBgW_Kc::load_file(*descriptor->collision),
            m_clsn_mat,
            FX32_CONST(1.0),
            m_angle.y,
            *descriptor->clps
    );
    m_mesh_collider.set_stood_on_callback((::StoodOnCallback)&StoodOnCallback);
    return 1;
}

void daObjGuragura_c::tilt_toward(unsigned char* rider)
{
    Vector3 v;
    Vector3 axis;
    m_bumped = 1;
    g_scratch_mtx = m_clsn_mat;
    MTX_Inverse43(&g_scratch_mtx, &g_scratch_mtx);
    MTX_MultVec43(&((dActor_c*)rider)->m_pos, &g_scratch_mtx, &v);
    v.y = v.y << 1;
    axis.x = 0;
    axis.z = 0;
    axis.y = FX32_ONE;
    quaternion_from_vector3(m_tilt_target, &axis, &v);
    quaternion_normalize(m_tilt_target);
    m_settle_delay = OBJ_GURAGURA_TILT_TOWARD_SETTLE_DELAY_FRAMES;
}

#pragma long_calls on
void daObjGuragura_c::StoodOnCallback(void* collider, daObjGuragura_c* self, unsigned char* rider)
{
    self->tilt_toward(rider);
}
#pragma long_calls off
