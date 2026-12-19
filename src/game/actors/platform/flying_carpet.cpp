enum DAObjRcCarpetAssetId {
    ASSET_RC_CARPET_BMD = 0x0697,
    ASSET_RC_CARPET_KCL = 0x0698,
    ASSET_RC_CARPET_WAIT_BCA = 0x0699
};

#include "game/game_common.h"
#include "game/actors/platform/flying_carpet.h"
#include "game/actor/spawn_params.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/matrix_stack.h"

#define OBJ_RC_CARPET_RENDER_WAIT_TIMER_FRAMES_LIMIT 90

#define OBJ_RC_CARPET_CLSN_SCALE 0x199

struct FlyingCarpetResources {
    SharedFilePtr *model;
    SharedFilePtr *collision;
    CLPSBlock *clps;
};

typedef char
    FlyingCarpetResourcesSizeMustBe0x0c[sizeof(FlyingCarpetResources) == 0x0c ? 1 : -1];

extern ModelFile g_kokuten_model_file;
extern ModelFile g_rc_carpet_model_file;
extern AnimFile g_rc_carpet_wait_animation_file;
extern ClsnFile g_rc_carpet_collision_file;

extern CLPSBlock s_obj_rc_carpet_clps0;

extern CLPSBlock s_obj_rc_carpet_clps1;

FlyingCarpetResources s_rc_carpet_resources = {&g_rc_carpet_model_file, &g_rc_carpet_collision_file,
                                             &s_obj_rc_carpet_clps0};

daObjRcCarpet_c *da_obj_rc_carpet_c_class_init() {
    return new daObjRcCarpet_c();
}

extern "C" SpawnInfo<daObjRcCarpet_c> g_profile_rc_carpet = {
    da_obj_rc_carpet_c_class_init,
    0x0082,
    0x0104,
    0x00000002,
    0x00000000,
    0x00300000,
    0x01000000,
    0x00000000,
};

int daObjRcCarpet_c::init_resources() {
    dExtSimpleModel_c::load_file(g_kokuten_model_file);
    BMDFile *model_file = dExtSimpleModel_c::load_file(*s_rc_carpet_resources.model);
    m_anm_model.set_file(model_file, 1, -1);
    dExtFrameCtrl_c::load_file(g_rc_carpet_wait_animation_file);
    m_anm_model.set_anim((BCAFile *)g_rc_carpet_wait_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    update_model_transform();
    update_clsn_pos_and_rot();
    KCLFile *collision_file = dBgW_Kc::load_file(*s_rc_carpet_resources.collision);
    m_mesh_collider.set_file(collision_file, m_clsn_mat, OBJ_RC_CARPET_CLSN_SCALE, m_angle.y, *s_rc_carpet_resources.clps);
    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_and_angs);
    m_path_speed = FX32_CONST(10);
    m_horz_speed = m_path_speed;
    base_init_resources();
    m_path_direction = 1;
    m_respawn_after_fall = 1;
    return 1;
}

int daObjRcCarpet_c::Behavior() {
    if (m_after_clsn_ran)
        approach_linear(m_ride_dip_y, -FX32_CONST(20), FX32_CONST(5));
    else
        approach_linear(m_ride_dip_y, 0, FX32_CONST(5));
    base_behavior();
    m_anm_model.Advance();
    update_model_transform();
    update_clsn_transform();
    is_clsn_in_range(0, 0);
    return 1;
}

int daObjRcCarpet_c::Render() {
    if (m_wait_timer < OBJ_RC_CARPET_RENDER_WAIT_TIMER_FRAMES_LIMIT && (m_wait_timer & 1))
        return 1;
    m_anm_model.Render(0);
    return 1;
}

int daObjRcCarpet_c::cleanup_resources() {
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();
    g_kokuten_model_file.Release();
    s_rc_carpet_resources.model->Release();
    s_rc_carpet_resources.collision->Release();
    g_rc_carpet_wait_animation_file.Release();
    return 1;
}

void daObjRcCarpet_c::update_model_transform() {
    matrix4_x3_from_rotation_xyz_ext(&m_anm_model.mat4x3, m_angle.x, m_angle.y, m_angle.z);
    m_anm_model.mat4x3.t.x = m_pos.x >> 3;
    m_anm_model.mat4x3.t.y = (m_pos.y + m_ride_dip_y) >> 3;
    m_anm_model.mat4x3.t.z = m_pos.z >> 3;
}

void daObjRcCarpet_c::update_clsn_transform() {
    m_clsn_mat = m_anm_model.mat4x3;
    m_clsn_mat.t.x = m_pos.x;
    m_clsn_mat.t.y = m_pos.y + m_ride_dip_y;
    m_clsn_mat.t.z = m_pos.z;
    m_mesh_collider.Transform(m_clsn_mat, m_angle.y);
}

ModelFile g_rc_carpet_model_file(ASSET_RC_CARPET_BMD);
AnimFile g_rc_carpet_wait_animation_file(ASSET_RC_CARPET_WAIT_BCA);
ClsnFile g_rc_carpet_collision_file(ASSET_RC_CARPET_KCL);

extern "C" {
u32 s_rc_carpet_bss_tail[2];
}
