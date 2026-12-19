#include "game/actors/platform/cove_floating_platform.h"
#include "game/actor/spawn_params.h"
#include "engine/file/shared_file_ref.h"

extern "C" DaObjFloatBoardCResources s_ki_ita_resources;

daObjKi_Ita_c *da_obj_ki_ita_c_class_init() {
    return new daObjKi_Ita_c();
}

extern "C" SpawnInfo<daObjKi_Ita_c> g_profile_ki_ita = {
    da_obj_ki_ita_c_class_init,
    0x003c,
    0x00b8,
    2,
    0,
    0x00250000,
    0x02000000,
    0,
};

int daObjKi_Ita_c::init_resources() {
    return init_resources_from(&s_ki_ita_resources);
}

enum DaObjKiItaCAssetId {
    ASSET_KI_ITA_BMD = 0x0641,
    ASSET_KI_ITA_KCL = 0x0642
};

ModelFile g_ki_ita_model_file(ASSET_KI_ITA_BMD);
ClsnFile g_ki_ita_collision_file(ASSET_KI_ITA_KCL);

extern struct CLPSBlock s_obj_ki_ita_clps;
DaObjFloatBoardCResources s_ki_ita_resources = {
    &g_ki_ita_model_file,
    &g_ki_ita_collision_file,
    &s_obj_ki_ita_clps,
};
