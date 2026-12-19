enum DAObjBkFallBlockAssetId {
    ASSET_BK_DOWN_B_BMD = 0x058f,
    ASSET_BK_DOWN_B_KCL = 0x0590
};

#include "game/actors/platform/fortress_fall_block.h"
#include "engine/file/shared_file_ref.h"

#include "engine/file/resource_spec.h"

extern ResourceDescriptor s_bk_fall_block_resources;

daObjBk_Fall_Block_c* da_obj_bk_fall_block_c_class_init()
{
    return new daObjBk_Fall_Block_c();
}

s32 daObjBk_Fall_Block_c::init_resources()
{
    return init_resources_from(&s_bk_fall_block_resources);
}

s32 daObjBk_Fall_Block_c::cleanup_resources()
{
    return cleanup_resources_from(&s_bk_fall_block_resources);
}

ModelFile g_bk_down_b_model_file(ASSET_BK_DOWN_B_BMD);
ClsnFile g_bk_down_b_collision_file(ASSET_BK_DOWN_B_KCL);

extern struct CLPSBlock s_obj_bk_fall_block_clps;

ResourceDescriptor s_bk_fall_block_resources = {
    &g_bk_down_b_model_file,
    &g_bk_down_b_collision_file,
    &s_obj_bk_fall_block_clps,
};

extern "C" {
u32 s_bk_fall_block_bss_tail[1];
}
