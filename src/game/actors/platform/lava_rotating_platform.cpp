enum DaObjFlKomaDCAssetId { ASSET_FL_KOMA_D_BMD = 0x05f5, ASSET_FL_KOMA_D_KCL = 0x05f6 };

#pragma defer_codegen off

#include "game/actor/spawn_params.h"
#include "game/actors/platform/lava_rotating_platform.h"
#include "engine/file/shared_file_ref.h"

#include "engine/file/resource_spec.h"

extern "C" ResourceDescriptor s_fl_koma_d_resources;

daObjFl_Koma_D_c::~daObjFl_Koma_D_c() {}

int daObjFl_Koma_D_c::cleanup_resources() {
    return cleanup_resources_from(&s_fl_koma_d_resources);
}

int daObjFl_Koma_D_c::init_resources() {
    return init_resources_from(&s_fl_koma_d_resources, DEG(1.40625)) ;
}

daObjFl_Koma_D_c *da_obj_fl_koma_d_c_class_init(void) {
    return new daObjFl_Koma_D_c;
}

ModelFile g_fl_koma_d_model_file(ASSET_FL_KOMA_D_BMD);
ClsnFile g_fl_koma_d_collision_file(ASSET_FL_KOMA_D_KCL);

extern CLPSBlock s_fl_koma_d_clps_block;

ResourceDescriptor s_fl_koma_d_resources = {
    &g_fl_koma_d_model_file,
    &g_fl_koma_d_collision_file,
    &s_fl_koma_d_clps_block,
};

extern "C" SpawnInfo<daObjFl_Koma_D_c> g_profile_fl_koma_d = {da_obj_fl_koma_d_c_class_init,
                                                              80,
                                                              288,
                                                              0x00000002,
                                                              0x00060000,
                                                              0x00380000,
                                                              0x02000000,
                                                              0x00000000};
