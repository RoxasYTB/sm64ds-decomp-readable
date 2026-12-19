enum DAObjKm1DorifuAssetId {
    ASSET_KM1_DORIFU0_BMD = 0x0649,
    ASSET_KM1_DORIFU0_KCL = 0x064a,
    ASSET_KM1_DORIFU1_BMD = 0x064b,
    ASSET_KM1_DORIFU1_KCL = 0x064c,
    ASSET_KM1_DORIFU2_BMD = 0x064d,
    ASSET_KM1_DORIFU2_KCL = 0x064e,
    ASSET_KM1_DORIFU3_BMD = 0x064f,
    ASSET_KM1_DORIFU3_KCL = 0x0650,
    ASSET_KM1_DORIFU4_BMD = 0x0651,
    ASSET_KM1_DORIFU4_KCL = 0x0652
};

#include "game/actors/platform/dark_world_stairs.h"
#include "game/actor/spawn_params.h"
#include "engine/collision/surface_params.h"

extern ModelFileRef g_km1_dorifu0_model_file;
extern CollisionFileRef g_km1_dorifu0_collision_file;
extern CLPSBlock s_km1_dorifu0_clps;
extern ModelFileRef g_km1_dorifu1_model_file;
extern CollisionFileRef g_km1_dorifu1_collision_file;
extern CLPSBlock s_km1_dorifu1_clps;
extern ModelFileRef g_km1_dorifu2_model_file;
extern CollisionFileRef g_km1_dorifu2_collision_file;
extern CLPSBlock s_km1_dorifu2_clps;
extern ModelFileRef g_km1_dorifu3_model_file;
extern CollisionFileRef g_km1_dorifu3_collision_file;
extern CLPSBlock s_km1_dorifu3_clps;
extern ModelFileRef g_km1_dorifu4_model_file;
extern CollisionFileRef g_km1_dorifu4_collision_file;
extern CLPSBlock s_km1_dorifu4_clps;

daObjKm1_Dorifu_c* da_obj_km1_dorifu_c_class_init()
{
    return new daObjKm1_Dorifu_c();
}

extern "C" SpawnInfo<daObjKm1_Dorifu_c> g_profile_km1_dorifu
        = { da_obj_km1_dorifu_c_class_init, 0x0086, 0x00af, 0, 0x00500000, 0x01000000, 0x02000000, 0 };

DaObjDorifuResources s_km1_dorifu_resources[5]
        = { { &g_km1_dorifu0_model_file, &g_km1_dorifu0_collision_file, &s_km1_dorifu0_clps },
            { &g_km1_dorifu1_model_file, &g_km1_dorifu1_collision_file, &s_km1_dorifu1_clps },
            { &g_km1_dorifu2_model_file, &g_km1_dorifu2_collision_file, &s_km1_dorifu2_clps },
            { &g_km1_dorifu3_model_file, &g_km1_dorifu3_collision_file, &s_km1_dorifu3_clps },
            { &g_km1_dorifu4_model_file, &g_km1_dorifu4_collision_file, &s_km1_dorifu4_clps } };

s32 daObjKm1_Dorifu_c::init_resources()
{
    return daObjDorifu_c::init_resources(s_km1_dorifu_resources);
}

s32 daObjKm1_Dorifu_c::cleanup_resources()
{
    return daObjDorifu_c::cleanup_resources(s_km1_dorifu_resources);
}

ModelFileRef g_km1_dorifu0_model_file(ASSET_KM1_DORIFU0_BMD);
ModelFileRef g_km1_dorifu1_model_file(ASSET_KM1_DORIFU1_BMD);
ModelFileRef g_km1_dorifu2_model_file(ASSET_KM1_DORIFU2_BMD);
ModelFileRef g_km1_dorifu3_model_file(ASSET_KM1_DORIFU3_BMD);
ModelFileRef g_km1_dorifu4_model_file(ASSET_KM1_DORIFU4_BMD);
CollisionFileRef g_km1_dorifu0_collision_file(ASSET_KM1_DORIFU0_KCL);
CollisionFileRef g_km1_dorifu1_collision_file(ASSET_KM1_DORIFU1_KCL);
CollisionFileRef g_km1_dorifu2_collision_file(ASSET_KM1_DORIFU2_KCL);
CollisionFileRef g_km1_dorifu3_collision_file(ASSET_KM1_DORIFU3_KCL);
CollisionFileRef g_km1_dorifu4_collision_file(ASSET_KM1_DORIFU4_KCL);
