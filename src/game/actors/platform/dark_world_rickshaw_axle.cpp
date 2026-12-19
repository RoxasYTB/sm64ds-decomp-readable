enum DAObjKm1KurumajikuAssetId {
    ASSET_KM1_KURUMAJIKU_BMD = 0x0655,
    ASSET_KM1_KURUMAJIKU_KCL = 0x0656
};

#include "game/actors/platform/dark_world_rickshaw_axle.h"
#include "game/actor/spawn_params.h"
#include "engine/file/shared_file_ref.h"

extern daObjKurumajiku_c::Resources s_km1_kurumajiku_resources;

extern CLPSBlock s_obj_km1_kurumajiku_clps;

enum { CART_ACTOR_ID = 0x88 };

daObjKm1_Kurumajiku_c *da_obj_km1_kurumajiku_c_class_init() {
    return new daObjKm1_Kurumajiku_c();
}

extern "C" SpawnInfo<daObjKm1_Kurumajiku_c> g_profile_km1_kurumajiku = {
    da_obj_km1_kurumajiku_c_class_init,
    0x0089,
    0x00b2,
    2,
    0,
    0x00300000,
    0x01000000,
    0};

s32 daObjKm1_Kurumajiku_c::init_resources() {
    return init_resources_from(&s_km1_kurumajiku_resources, CART_ACTOR_ID);
}

s32 daObjKm1_Kurumajiku_c::cleanup_resources() {
    return cleanup_resources_from(&s_km1_kurumajiku_resources);
}

ModelFile g_km1_kurumajiku_model_file(ASSET_KM1_KURUMAJIKU_BMD);
ClsnFile g_km1_kurumajiku_collision_file(ASSET_KM1_KURUMAJIKU_KCL);

daObjKurumajiku_c::Resources s_km1_kurumajiku_resources = {
    &g_km1_kurumajiku_model_file,
    &g_km1_kurumajiku_collision_file,
    &s_obj_km1_kurumajiku_clps,
};
