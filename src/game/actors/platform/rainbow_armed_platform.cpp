enum DAObjRcGuruguruAssetId { ASSET_RC_GURUGURU_BMD = 0x06a4, ASSET_RC_GURUGURU_KCL = 0x06a5 };

#include "game/actor/spawn_params.h"
#include "game/actors/platform/rainbow_armed_platform.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "engine/collision/surface_params.h"

#define MFLAG_OFF_SCREEN 0x8

#define OBJ_RC_GURUGURU_DEFAULT_SPIN -0x80

struct RcGuruguruAssets {
    SharedFilePtr *model_file;
    SharedFilePtr *clsn_file;
    CLPSBlock *clps;
};
extern RcGuruguruAssets s_rc_guruguru_assets;

static inline int is_off_screen(dActor_c *actor) {
    return (actor->m_flags & MFLAG_OFF_SCREEN) != 0;
}

daObjRc_Guruguru_c *da_obj_rc_guruguru_c_class_init() {
    return new daObjRc_Guruguru_c();
}

s32 daObjRc_Guruguru_c::init_resources() {
    m_model.set_file(dExtSimpleModel_c::load_file(*s_rc_guruguru_assets.model_file), 1, -1);
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();

    KCLFile *kcl = dBgW_Kc::load_file(*s_rc_guruguru_assets.clsn_file);
    m_mesh_collider.set_file(kcl, m_clsn_mat, FX32_CONST(1.0), m_angle.y, *s_rc_guruguru_assets.clps);

    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_and_angs);

    m_ang_vel_y = OBJ_RC_GURUGURU_DEFAULT_SPIN;
    if (m_angle.z != 0)
        m_ang_vel_y = m_angle.z;
    return 1;
}

s32 daObjRc_Guruguru_c::Behavior() {
    m_angle.y += m_ang_vel_y;

    if (is_off_screen(this)) {
        if (m_mesh_collider.is_enabled())
            m_mesh_collider.disable();
        return 1;
    }

    update_model_pos_and_rot_y();
    if (is_clsn_in_range(0, 0))
        update_clsn_pos_and_rot();
    return 1;
}

s32 daObjRc_Guruguru_c::Render() {
    m_model.Render(0);
    return 1;
}

s32 daObjRc_Guruguru_c::cleanup_resources() {
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();

    s_rc_guruguru_assets.model_file->Release();
    s_rc_guruguru_assets.clsn_file->Release();
    return 1;
}

ModelFile g_rc_guruguru_model_file(ASSET_RC_GURUGURU_BMD);
ClsnFile g_rc_guruguru_collision_file(ASSET_RC_GURUGURU_KCL);

extern CLPSBlock s_obj_rc_guruguru_clps;

RcGuruguruAssets s_rc_guruguru_assets = {
    &g_rc_guruguru_model_file,
    &g_rc_guruguru_collision_file,
    &s_obj_rc_guruguru_clps,
};

extern "C" SpawnInfo<daObjRc_Guruguru_c> g_profile_rc_guruguru = {da_obj_rc_guruguru_c_class_init,
                                                                  132,
                                                                  262,
                                                                  0x00000002,
                                                                  0x00000000,
                                                                  0x00800000,
                                                                  0x02000000,
                                                                  0x00000000};
