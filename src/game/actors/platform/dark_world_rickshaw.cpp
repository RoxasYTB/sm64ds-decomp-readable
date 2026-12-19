enum DAObjKm1KurumaAssetId {
    ASSET_KM1_KURUMA_BMD = 0x0653,
    ASSET_KM1_KURUMA_KCL = 0x0654
};

#include "game/actors/platform/dark_world_rickshaw.h"
#include "game/actor/spawn_params.h"
#include "engine/file/shared_file_ref.h"

extern daObjKuruma_c::ResourceSet s_km1_kuruma_resources;

extern struct CLPSBlock s_obj_km1_kuruma_clps;

daObjKm1_Kuruma_c* da_obj_km1_kuruma_c_class_init()
{
    return new daObjKm1_Kuruma_c();
}

extern "C" SpawnInfo<daObjKm1_Kuruma_c> g_profile_km1_kuruma
        = { da_obj_km1_kuruma_c_class_init, 0x0088, 0x00b1, 2, 0, 0x00200000, 0x01000000, 0 };

s32 daObjKm1_Kuruma_c::init_resources()
{
    return init_resources_from(&s_km1_kuruma_resources);
}

s32 daObjKm1_Kuruma_c::cleanup_resources()
{
    return cleanup_resources_from(&s_km1_kuruma_resources);
}

ModelFileRef g_km1_kuruma_model_file(ASSET_KM1_KURUMA_BMD);
CollisionFileRef g_km1_kuruma_collision_file(ASSET_KM1_KURUMA_KCL);

daObjKuruma_c::ResourceSet s_km1_kuruma_resources = {
    &g_km1_kuruma_model_file,
    &g_km1_kuruma_collision_file,
    &s_obj_km1_kuruma_clps,
};
