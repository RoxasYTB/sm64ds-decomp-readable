enum DAObjKm3KurumaAssetId {
    ASSET_KM3_KURUMA_BMD = 0x067f,
    ASSET_KM3_KURUMA_KCL = 0x0680
};

#include "engine/file/shared_file_ref.h"
#include "engine/collision/surface_params.h"
#include "game/actors/platform/rickshaw.h"

extern ModelFileRef g_km3_kuruma_model_file;
extern CollisionFileRef g_km3_kuruma_collision_file;

extern CLPSBlock g_km3_kuruma_clps;

daObjKuruma_c::ResourceSet g_km3_kuruma_resources
        = { &g_km3_kuruma_model_file, &g_km3_kuruma_collision_file, &g_km3_kuruma_clps };

#include "game/actors/platform/sky_rickshaw.h"
#include "game/actor/spawn_params.h"

daObjKm3_Kuruma_c* da_obj_km3_kuruma_c_class_init()
{
    return new daObjKm3_Kuruma_c();
}

extern "C" SpawnInfo<daObjKm3_Kuruma_c> g_profile_km3_kuruma
        = { da_obj_km3_kuruma_c_class_init, 0x0097, 0x00de, 2, 0, 0x00200000, 0x01000000, 0 };

s32 daObjKm3_Kuruma_c::init_resources()
{
    return init_resources_from(&g_km3_kuruma_resources);
}

s32 daObjKm3_Kuruma_c::cleanup_resources()
{
    return cleanup_resources_from(&g_km3_kuruma_resources);
}

ModelFileRef g_km3_kuruma_model_file(ASSET_KM3_KURUMA_BMD);
CollisionFileRef g_km3_kuruma_collision_file(ASSET_KM3_KURUMA_KCL);
