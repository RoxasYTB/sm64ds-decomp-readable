enum DAObjKm2FallBlockAssetId {
    ASSET_KM2_KUZURE_BMD = 0x0661,
    ASSET_KM2_KUZURE_KCL = 0x0662
};

#include "game/actors/platform/fire_sea_falling_block.h"
#include "engine/file/shared_file_ref.h"

#include "engine/file/resource_spec.h"

extern ModelFileRef g_km2_kuzure_model_file;
extern CollisionFileRef g_km2_kuzure_collision_file;
extern CLPSBlock s_obj_km2_fall_block_clps;

ResourceSpec s_km2_fall_block_resources = {
    &g_km2_kuzure_model_file,
    &g_km2_kuzure_collision_file,
    &s_obj_km2_fall_block_clps,
};

daObjKm2_Fall_Block_c* da_obj_km2_fall_block_c_class_init()
{
    return new daObjKm2_Fall_Block_c();
}

s32 daObjKm2_Fall_Block_c::init_resources()
{
    return init_resources_from(&s_km2_fall_block_resources);
}

s32 daObjKm2_Fall_Block_c::cleanup_resources()
{
    return cleanup_resources_from(&s_km2_fall_block_resources);
}

ModelFileRef g_km2_kuzure_model_file(ASSET_KM2_KUZURE_BMD);
CollisionFileRef g_km2_kuzure_collision_file(ASSET_KM2_KUZURE_KCL);

u8 s_km2_fall_block_bss_tail[0x10];
