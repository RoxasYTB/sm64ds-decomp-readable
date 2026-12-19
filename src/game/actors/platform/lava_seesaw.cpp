enum DaObjFlSeesawCAssetId { ASSET_FL_SHISO_BMD = 0x0610, ASSET_FL_SHISO_KCL = 0x0611 };

#include "engine/math/matrix_types.h"
#include "game/actors/platform/lava_seesaw.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "game/actor/spawn_params.h"

#define OBJ_FL_SEESAW_BEHAVIOR_SWING_COOLDOWN_FRAMES 30
#define OBJ_FL_SEESAW_SWING_STEP 0x10

extern ModelFile g_fl_shiso_model_file;
extern ClsnFile g_fl_shiso_collision_file;
extern CLPSBlock s_fl_shiso_clps_block;

#pragma defer_codegen off

daObjFl_Seesaw_c::~daObjFl_Seesaw_c() {}

void daObjFl_Seesaw_c::update_model_transform() {
    matrix4_x3_from_rotation_xyz_ext(&m_model.mat4x3, m_angle.x, m_angle.y, m_angle.z);
    m_model.mat4x3.t.x = m_pos.x >> 3;
    m_model.mat4x3.t.y = m_pos.y >> 3;
    m_model.mat4x3.t.z = m_pos.z >> 3;
}

s32 daObjFl_Seesaw_c::cleanup_resources() {
    if (m_mesh_collider.is_enabled()) {
        m_mesh_collider.disable();
    }
    g_fl_shiso_model_file.Release();
    g_fl_shiso_collision_file.Release();
    return 1;
}

s32 daObjFl_Seesaw_c::Render() {
    m_model.Render(0);
    return 1;
}

s32 daObjFl_Seesaw_c::Behavior() {
    m_mesh_collider.set_clip_radius(FX32_CONST(1616));
    if (dec_if_above0_byte(&m_swing_cooldown) == 0) {
        m_angle.x += m_swing_step;
        if (m_angle.x >= DEG(5.625) || m_angle.x <= -DEG(5.625)) {
            m_swing_step = -m_swing_step;
            m_swing_cooldown = OBJ_FL_SEESAW_BEHAVIOR_SWING_COOLDOWN_FRAMES;
        }
    }
    update_model_transform();
    if (is_clsn_in_range(0, 0) != 0) {
        update_clsn_pos_and_rot();
    }
    return 1;
}

s32 daObjFl_Seesaw_c::init_resources() {
    m_model.set_file(dExtSimpleModel_c::load_file(g_fl_shiso_model_file), 1, -1);
    update_model_transform();
    update_clsn_pos_and_rot();
    KCLFile *kcl = dBgW_Kc::load_file(g_fl_shiso_collision_file);
    m_mesh_collider.set_file(kcl, m_clsn_mat, FX32_CONST(1.0), m_angle.y, s_fl_shiso_clps_block);
    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_with_transform);
    m_swing_step = -OBJ_FL_SEESAW_SWING_STEP;
    return 1;
}

daObjFl_Seesaw_c *da_obj_fl_seesaw_c_class_init() {
    return new daObjFl_Seesaw_c();
}

ModelFile g_fl_shiso_model_file(ASSET_FL_SHISO_BMD);
ClsnFile g_fl_shiso_collision_file(ASSET_FL_SHISO_KCL);

extern "C" SpawnInfo<daObjFl_Seesaw_c> g_profile_fl_seesaw = {da_obj_fl_seesaw_c_class_init,
                                                              77,
                                                              285,
                                                              0x00000002,
                                                              0x00000000,
                                                              0x00650000,
                                                              0x02000000,
                                                              0x00000000};
