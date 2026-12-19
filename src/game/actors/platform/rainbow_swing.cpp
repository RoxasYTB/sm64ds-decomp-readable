enum DAObjRcBurankoAssetId {
    ASSET_RC_BURANKO_BMD = 0x0695,
    ASSET_RC_BURANKO_KCL = 0x0696
};

#include "game/game_common.h"
#include "game/actors/platform/rainbow_swing.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "engine/math/matrix_stack.h"

#define OBJ_RC_BURANKO_SWING_ACCEL 4
struct KCLFile;
extern CollisionFileRef g_rc_buranko_collision_file;
extern ModelFileRef g_rc_buranko_model_file;
extern CLPSBlock s_obj_rc_buranko_clps;

daObjRcBuranko_c* da_obj_rc_buranko_c_class_init()
{
    return new daObjRcBuranko_c();
}

int daObjRcBuranko_c::init_resources()
{
    m_model.set_file(dExtSimpleModel_c::load_file(g_rc_buranko_model_file), 1, -1);

    m_angle.z = DEG(45);
    update_model_matrix();
    update_clsn_pos_and_rot();

    KCLFile* kcl = dBgW_Kc::load_file(g_rc_buranko_collision_file);
    m_mesh_collider.set_file(kcl, m_clsn_mat, FX32_CONST(1.0), m_angle.y, s_obj_rc_buranko_clps);

    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_with_transform);

    return 1;
}

int daObjRcBuranko_c::behavior()
{
    if (m_angle.z < 0)
        m_swing_vel_z += OBJ_RC_BURANKO_SWING_ACCEL;
    else
        m_swing_vel_z -= OBJ_RC_BURANKO_SWING_ACCEL;

    m_angle.z += m_swing_vel_z;

    update_model_matrix();
    if (is_clsn_in_range(0, 0))
        update_clsn_pos_and_rot();

    return 1;
}

int daObjRcBuranko_c::render()
{
    m_model.render(0);
    return 1;
}

int daObjRcBuranko_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();

    g_rc_buranko_model_file.release();
    g_rc_buranko_collision_file.release();
    return 1;
}

void daObjRcBuranko_c::update_model_matrix()
{
    matrix4_x3_from_rotation_xyz_ext(&m_model.mat4x3, m_angle.x, m_angle.y, m_angle.z);

    m_model.mat4x3.t.x = m_pos.x >> 3;
    m_model.mat4x3.t.y = m_pos.y >> 3;
    m_model.mat4x3.t.z = m_pos.z >> 3;
}

ModelFileRef g_rc_buranko_model_file(ASSET_RC_BURANKO_BMD);
CollisionFileRef g_rc_buranko_collision_file(ASSET_RC_BURANKO_KCL);
