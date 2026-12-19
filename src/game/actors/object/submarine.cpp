enum DaObjWlSubmarineCAssetId {
    ASSET_WL_SUBMARINE_BMD = 0x06dc,
    ASSET_WL_SUBMARINE_KCL = 0x06dd
};

#include "engine/collision/surface_params.h"
#include "game/actor/spawn_params.h"
#include "game/actors/object/submarine.h"
#include "engine/file/shared_file_ref.h"
#include "engine/save/save_section.h"

#define OBJ_WL_SUBMARINE_CLSN_SCALE 0x199
#define OBJ_WL_SUBMARINE_SAVE_FLAGS 0x204

extern ModelFile submarine_model_file;
extern ClsnFile submarine_clsn_file;

extern CLPSBlock64 s_obj_wl_submarine_clps;

#pragma defer_codegen off

daObjWlSubmarine_c::~daObjWlSubmarine_c() {}

s32 daObjWlSubmarine_c::cleanup_resources() {
    if (m_mesh_collider.is_enabled()) {
        m_mesh_collider.disable();
    }
    submarine_model_file.Release();
    submarine_clsn_file.Release();
    return 1;
}

s32 daObjWlSubmarine_c::Render() {
    m_model.Render(0);
    return 1;
}

s32 daObjWlSubmarine_c::init_resources() {
    BMDFile *m = dExtSimpleModel_c::load_file(submarine_model_file);
    m_model.set_file(m, 1, -1);
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();
    {
        KCLFile *k = dBgW_Kc::load_file(submarine_clsn_file);
        m_mesh_collider.set_file(k, m_clsn_mat, OBJ_WL_SUBMARINE_CLSN_SCALE, m_angle.y,
                              *reinterpret_cast<CLPSBlock *>(&s_obj_wl_submarine_clps));
    }
    if (g_save_block.file.flags1 & OBJ_WL_SUBMARINE_SAVE_FLAGS)
        return 0;
    m_mesh_collider.Enable(this);
    return 1;
}

daObjWlSubmarine_c *da_obj_wl_submarine_c_class_init() {
    return new daObjWlSubmarine_c();
}

ModelFile submarine_model_file(ASSET_WL_SUBMARINE_BMD);
ClsnFile submarine_clsn_file(ASSET_WL_SUBMARINE_KCL);

extern "C" SpawnInfo<daObjWlSubmarine_c> g_profile_wl_submarine = {da_obj_wl_submarine_c_class_init,
                                                                   90,
                                                                   251,
                                                                   0x00000000,
                                                                   0x00000000,
                                                                   0x01000000,
                                                                   0x00000000,
                                                                   0x00000000};
