#pragma defer_codegen off

#include "game/actors/platform/rickshaw_axle.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"

#define OBJ_KURUMAJIKU_NUM_MOUNTED_ACTOR_IDS 4

#define OBJ_KURUMAJIKU_CLSN_SCALE 0x199

#define MFLAG_OFF_SCREEN 0x8

typedef char AxleResourcesSizeMustBe0x0c[sizeof(daObjKurumajiku_c::Resources) == 0x0c ? 1 : -1];

Vector3 s_kurumajiku_cart_mount_offsets[4] = {
    Vector3(0, 0x190000, 0x12c000),
    Vector3(0, -0x190000, 0x12c000),
    Vector3(0x190000, 0, 0x12c000),
    Vector3(-0x190000, 0, 0x12c000),
};

void da_obj_kurumajiku_c_emit_deleting_destructor(daObjKurumajiku_c* p)
{
    delete p;
}

void da_obj_kurumajiku_c_emit_destructor(daObjKurumajiku_c* p)
{
    p->~daObjKurumajiku_c();
}

int daObjKurumajiku_c::update_model_transform()
{
    matrix4_x3_from_rotation_zxy_ext(&m_model.mat4x3, 0, m_angle.y, m_angle.z);
    m_model.mat4x3.t.x = m_pos.x >> 3;
    m_model.mat4x3.t.y = m_pos.y >> 3;
    int z = m_pos.z >> 3;
    m_model.mat4x3.t.z = z;
    return z;
}

int daObjKurumajiku_c::cleanup_resources_from(Resources* resources)
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();
    resources->model->Release();
    resources->collision->Release();
    return 1;
}

s32 daObjKurumajiku_c::Render()
{
    m_model.Render(0);
    return 1;
}

s32 daObjKurumajiku_c::Behavior()
{
    int i;
    Vector3 mid;
    Vector3 res;
    m_angle.z += DEG(1.40625);
    int suppressed = (m_flags & MFLAG_OFF_SCREEN) != 0;
    if (suppressed)
        return 1;
    for (i = 0; i < OBJ_KURUMAJIKU_NUM_MOUNTED_ACTOR_IDS; i++) {
        if (m_mounted_actor_ids[i]) {
            dActor_c* rider = dActor_c::find_with_id(m_mounted_actor_ids[i]);
            if (rider) {
                mid.x = 0;
                mid.y = 0;
                mid.z = 0;
                matrix4_x3_from_rotation_xyz_ext(&g_scratch_mtx, m_angle.x, m_angle.y, m_angle.z);
                MTX_MultVec43(&s_kurumajiku_cart_mount_offsets[i], &g_scratch_mtx, &mid);
                vec3_add(&res, &m_pos, &mid);
                rider->m_pos.x = res.x;
                rider->m_pos.y = res.y;
                rider->m_pos.z = res.z;
            }
        }
    }
    update_model_transform();
    if (is_clsn_in_range(0, 0))
        update_clsn_pos_and_rot();
    return 1;
}

int daObjKurumajiku_c::init_resources_from(Resources* resources, unsigned int rider_actor_id)
{
    int i;
    void* file;

    file = dExtSimpleModel_c::load_file(*resources->model);
    m_model.set_file(static_cast<BMDFile*>(file), 1, -1);
    update_model_transform();
    update_clsn_pos_and_rot();
    file = dBgW_Kc::load_file(*resources->collision);
    m_mesh_collider.set_file(
            (KCLFile*)file, m_clsn_mat, OBJ_KURUMAJIKU_CLSN_SCALE, m_angle.y, *resources->clps
    );
    for (i = 0; i < OBJ_KURUMAJIKU_NUM_MOUNTED_ACTOR_IDS; i++) {
        m_mounted_actor_ids[i] = 0;
        dActor_c* rider = dActor_c::spawn(rider_actor_id, 0, m_pos, 0, m_area_id, -1);
        if (rider != 0)
            m_mounted_actor_ids[i] = rider->unique_id;
    }
    return 1;
}
