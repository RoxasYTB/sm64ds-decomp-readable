enum DAObjKm3DorifuAssetId {
    ASSET_KM3_DAN0_BMD = 0x066f,
    ASSET_KM3_DAN0_KCL = 0x0670,
    ASSET_KM3_DAN1_BMD = 0x0671,
    ASSET_KM3_DAN1_KCL = 0x0672,
    ASSET_KM3_DAN2_BMD = 0x0673,
    ASSET_KM3_DAN2_KCL = 0x0674,
    ASSET_KM3_DAN3_BMD = 0x0675,
    ASSET_KM3_DAN3_KCL = 0x0676,
    ASSET_KM3_DAN4_BMD = 0x0677,
    ASSET_KM3_DAN4_KCL = 0x0678
};

#include "game/actors/platform/sky_stairs.h"
#include "engine/file/shared_file_ref.h"

extern CLPSBlock s_obj_km3_dorifu_clps1;
extern CLPSBlock s_obj_km3_dorifu_clps2;
extern CLPSBlock s_obj_km3_dorifu_clps0;

extern SharedFileRef* s_km3_dorifu_resources[10];

daObjKm3_Dorifu_c* da_obj_km3_dorifu_c_class_init()
{
    return new daObjKm3_Dorifu_c();
}

s32 daObjKm3_Dorifu_c::init_resources()
{
    return daObjDorifu_c::init_resources((DaObjDorifuResources*)s_km3_dorifu_resources);
}

s32 daObjKm3_Dorifu_c::cleanup_resources()
{
    return daObjDorifu_c::cleanup_resources((DaObjDorifuResources*)s_km3_dorifu_resources);
}

ModelFileRef g_km3_dan0_model_file(ASSET_KM3_DAN0_BMD);
ModelFileRef g_km3_dan1_model_file(ASSET_KM3_DAN1_BMD);
ModelFileRef g_km3_dan2_model_file(ASSET_KM3_DAN2_BMD);
ModelFileRef g_km3_dan3_model_file(ASSET_KM3_DAN3_BMD);
ModelFileRef g_km3_dan4_model_file(ASSET_KM3_DAN4_BMD);
CollisionFileRef g_km3_dan0_collision_file(ASSET_KM3_DAN0_KCL);
CollisionFileRef g_km3_dan1_collision_file(ASSET_KM3_DAN1_KCL);
CollisionFileRef g_km3_dan2_collision_file(ASSET_KM3_DAN2_KCL);
CollisionFileRef g_km3_dan3_collision_file(ASSET_KM3_DAN3_KCL);
CollisionFileRef g_km3_dan4_collision_file(ASSET_KM3_DAN4_KCL);

SharedFileRef* s_km3_dorifu_resources[10] = {
    &g_km3_dan0_model_file, &g_km3_dan0_collision_file, (SharedFileRef*)&s_obj_km3_dorifu_clps0,
    &g_km3_dan1_model_file, &g_km3_dan1_collision_file, (SharedFileRef*)&s_obj_km3_dorifu_clps1,
    &g_km3_dan2_model_file, &g_km3_dan2_collision_file, (SharedFileRef*)&s_obj_km3_dorifu_clps2,
    &g_km3_dan3_model_file,
};
