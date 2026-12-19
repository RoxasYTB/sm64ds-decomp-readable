enum DAObjKm3KurumajikuAssetId {
    ASSET_KM3_KURUMAJIKU_BMD = 0x0681,
    ASSET_KM3_KURUMAJIKU_KCL = 0x0682
};

#include "engine/file/shared_file_ref.h"
#include "engine/collision/surface_params.h"
#include "game/actors/platform/rickshaw_axle.h"

extern ModelFileRef g_km3_kurumajiku_model_file;
extern CollisionFileRef g_km3_kurumajiku_collision_file;
extern CLPSBlock g_km3_kurumajiku_clps;

daObjKurumajiku_c::ResourceSet g_km3_kurumajiku_resources
        = { &g_km3_kurumajiku_model_file, &g_km3_kurumajiku_collision_file, &g_km3_kurumajiku_clps };

#include "game/actors/platform/sky_rickshaw_axle.h"
#include "game/actor/spawn_params.h"

enum {
    CART_ACTOR_ID = 0x97
};

daObjKm3_Kurumajiku_c* da_obj_km3_kurumajiku_c_class_init()
{
    return new daObjKm3_Kurumajiku_c();
}

extern "C" SpawnInfo<daObjKm3_Kurumajiku_c> g_profile_km3_kurumajiku
        = { da_obj_km3_kurumajiku_c_class_init, 0x0098, 0x00df, 2, 0, 0x00300000, 0x01000000, 0 };

s32 daObjKm3_Kurumajiku_c::init_resources()
{
    return init_resources_from(&g_km3_kurumajiku_resources, CART_ACTOR_ID);
}

s32 daObjKm3_Kurumajiku_c::cleanup_resources()
{
    return cleanup_resources_from(&g_km3_kurumajiku_resources);
}

ModelFileRef g_km3_kurumajiku_model_file(ASSET_KM3_KURUMAJIKU_BMD);
CollisionFileRef g_km3_kurumajiku_collision_file(ASSET_KM3_KURUMAJIKU_KCL);
