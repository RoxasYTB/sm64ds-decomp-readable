enum DAObjKm2GuraAssetId { ASSET_KM2_GURA_BMD = 0x065f, ASSET_KM2_GURA_KCL = 0x0660 };

#include "game/actors/platform/fire_sea_tilting_platform.h"
#include "game/actor/spawn_params.h"
#include "engine/file/shared_file_ref.h"

#include "engine/file/resource_spec.h"

extern ModelFile g_km2_gura_model_file;
extern ClsnFile g_km2_gura_collision_file;
extern CLPSBlock s_obj_km2_gura_clps;

extern "C" ResourceDescriptor s_km2_gura_resources = {&g_km2_gura_model_file, &g_km2_gura_collision_file,
                                                     &s_obj_km2_gura_clps};

daObjKm2_Gura_c *da_obj_km2_gura_c_class_init() {
    return new daObjKm2_Gura_c();
}

extern "C" SpawnInfo<daObjKm2_Gura_c> g_profile_km2_gura = {
    da_obj_km2_gura_c_class_init,
    0x008d,
    0x00d4,
    2,
    0x00120000,
    0x00200000,
    0x02000000,
    0,
};

s32 daObjKm2_Gura_c::init_resources() {
    return init_resources_from(&s_km2_gura_resources);
}

s32 daObjKm2_Gura_c::cleanup_resources() {
    return cleanup_resources_from(&s_km2_gura_resources);
}

ModelFile g_km2_gura_model_file(ASSET_KM2_GURA_BMD);
ClsnFile g_km2_gura_collision_file(ASSET_KM2_GURA_KCL);
