enum DAObjMcMetalnetAssetId { ASSET_MC_METALNET_BMD = 0x0691, ASSET_MC_METALNET_KCL = 0x0692 };

#include "engine/collision/surface_params.h"
#include "game/game_mode.h"
#include "game/actors/object/castle_metal_net.h"
#include "engine/file/shared_file_ref.h"
#include "engine/save/save_section.h"
#include "game/actor/spawn_params.h"

#define OBJ_MC_METALNET_VARIANT_MASK 0xff
#define OBJ_MC_METALNET_WATER_VARIANT 0xff
#define OBJ_MC_METALNET_STARS_TO_REMOVE 150
extern CLPSBlock s_obj_mc_metalnet_clps;

extern ModelFile g_mc_metalnet_model_file;
extern ClsnFile g_mc_metalnet_collision_file;

extern unsigned char g_game_mode;

unsigned char NumStars(void);

static inline int IsVsMode(void) {
    return g_game_mode == GAME_MODE_VS;
}

daObjMc_Metalnet_c *da_obj_mc_metalnet_c_class_init(void) {
    return new daObjMc_Metalnet_c();
}

s32 daObjMc_Metalnet_c::init_resources() {
    m_model.set_file(dExtSimpleModel_c::load_file(g_mc_metalnet_model_file), 1, -1);
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();

    KCLFile *kcl = dBgW_Kc::load_file(g_mc_metalnet_collision_file);
    m_mesh_collider.set_file(kcl, m_clsn_mat, FX32_CONST(1.0), m_angle.y, s_obj_mc_metalnet_clps);

    if ((param1 & OBJ_MC_METALNET_VARIANT_MASK) == OBJ_MC_METALNET_WATER_VARIANT) {
        if (!IsVsMode() && (g_save_block.file.flags2 & FILE_FLAGS2_BASEMENT_WATER_DRAINED) != 0)
            return 0;
    } else {
        if (!IsVsMode() && NumStars() >= OBJ_MC_METALNET_STARS_TO_REMOVE)
            return 0;
    }
    return 1;
}

s32 daObjMc_Metalnet_c::Behavior() {
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();

    if (IsVsMode()) {
        if (m_mesh_collider.is_enabled() == 0)
            m_mesh_collider.Enable(this);
    } else {
        is_clsn_in_range(0, 0);
    }
    return 1;
}

s32 daObjMc_Metalnet_c::Render() {
    m_model.Render(0);
    return 1;
}

void daObjMc_Metalnet_c::on_pending_destroy() {}

s32 daObjMc_Metalnet_c::cleanup_resources() {
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();

    g_mc_metalnet_model_file.Release();
    g_mc_metalnet_collision_file.Release();
    return 1;
}

ModelFile g_mc_metalnet_model_file(ASSET_MC_METALNET_BMD);
ClsnFile g_mc_metalnet_collision_file(ASSET_MC_METALNET_KCL);

extern "C" SpawnInfo<daObjMc_Metalnet_c> g_profile_mc_metalnet = {da_obj_mc_metalnet_c_class_init,
                                                                  339,
                                                                  339,
                                                                  0x00000002,
                                                                  0x00000000,
                                                                  0x00500000,
                                                                  0x01000000,
                                                                  0x00000000};
