enum DAObjKm2UkishimaAssetId {
    ASSET_KM2_UKISHIMA_BMD = 0x066b,
    ASSET_KM2_UKISHIMA_KCL = 0x066c
};

#include "game/actors/platform/fire_sea_floating_floor.h"
#include "game/actor/spawn_params.h"
#include "engine/file/shared_file_ref.h"

extern ModelFileRef g_km2_ukishima_model_file;
extern CollisionFileRef g_km2_ukishima_collision_file;
extern CLPSBlock s_obj_km2_ukishima_clps;

daObjUkiyuka_c::ResourceSet s_km2_ukishima_resources = {
    &g_km2_ukishima_model_file,
    &g_km2_ukishima_collision_file,
    &s_obj_km2_ukishima_clps,
};

enum {
    BOB_AMPLITUDE = 0xf50
};

daObjKm2_Ukishima_c* da_obj_km2_ukishima_c_class_init()
{
    return new daObjKm2_Ukishima_c();
}

extern "C" SpawnInfo<daObjKm2_Ukishima_c> g_profile_km2_ukishima
        = { da_obj_km2_ukishima_c_class_init, 0x0091, 0x00d8, 2, 0x00060000, 0x01000000, 0x02000000, 0 };

s32 daObjKm2_Ukishima_c::init_resources()
{
    return init_resources_from(&s_km2_ukishima_resources, BOB_AMPLITUDE);
}

s32 daObjKm2_Ukishima_c::cleanup_resources()
{
    return cleanup_resources_from(&s_km2_ukishima_resources);
}

ModelFileRef g_km2_ukishima_model_file(ASSET_KM2_UKISHIMA_BMD);
CollisionFileRef g_km2_ukishima_collision_file(ASSET_KM2_UKISHIMA_KCL);
